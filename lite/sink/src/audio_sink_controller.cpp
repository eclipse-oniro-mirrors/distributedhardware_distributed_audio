/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "audio_sink_controller.h"

#include <cctype>
#include <chrono>
#include <cstdio>
#include <exception>
#include <utility>
#include <vector>

#include "bounded_frame_queue.h"
#include "softbus_transport.h"
#include "wire_encoder.h"

#ifdef HI_LOG_ENABLE
#include "distributed_hardware_log.h"
#undef DH_LOG_TAG
#define DH_LOG_TAG "AudioSinkLite"
#endif

namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr uint32_t DRAIN_MAX_FRAMES = 16U;
constexpr uint64_t SEND_FAILURE_THRESHOLD = 10U;
constexpr int32_t POP_TIMEOUT_MS = 50;
constexpr int32_t SLOW_READ_RETRY_MS = 10;
constexpr int32_t CONTROL_WAIT_TIMEOUT_S = 10;
constexpr const char *DH_ID_MIC = "134217729";
constexpr const char *DEFAULT_TASK_CODE = "0";

int64_t NowUs()
{
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const int64_t us = std::chrono::duration_cast<std::chrono::microseconds>(now).count();
    return (us > 0) ? us : 1;
}

bool IsTokenChar(char ch)
{
    return (std::isalnum(static_cast<unsigned char>(ch)) != 0) || ch == '-' || ch == '_' || ch == '.';
}

std::string SanitizeToken(const std::string &value)
{
    std::string out;
    out.reserve(value.size());
    for (char ch : value) {
        if (IsTokenChar(ch)) {
            out.push_back(ch);
        }
    }
    return out;
}

std::string FindJsonValue(const std::string &json, const std::string &key)
{
    if (json.empty() || key.empty()) {
        return std::string();
    }
    const std::string token = "\"" + key + "\"";
    size_t pos = json.find(token);
    if (pos == std::string::npos) {
        return std::string();
    }
    pos = json.find(':', pos + token.size());
    if (pos == std::string::npos) {
        return std::string();
    }
    ++pos;
    while (pos < json.size() && std::isspace(static_cast<unsigned char>(json[pos])) != 0) {
        ++pos;
    }
    if (pos >= json.size()) {
        return std::string();
    }
    if (json[pos] == '"') {
        std::string out;
        for (++pos; pos < json.size(); ++pos) {
            const char ch = json[pos];
            if (ch == '\\' && pos + 1U < json.size()) {
                out.push_back(json[++pos]);
            } else if (ch == '"') {
                break;
            } else {
                out.push_back(ch);
            }
        }
        return SanitizeToken(out);
    }
    const size_t start = pos;
    while (pos < json.size() && IsTokenChar(json[pos])) {
        ++pos;
    }
    return json.substr(start, pos - start);
}

void LogText(const std::string &text)
{
#ifdef HI_LOG_ENABLE
    DHLOGI("%{public}s", text.c_str());
#endif
    (void)std::fprintf(stderr, "%s\n", text.c_str());
}
} // namespace

AudioSinkController::AudioSinkController(std::shared_ptr<ICaptureSource> capture, const CaptureFormat &format)
    : capture_(std::move(capture)), format_(format)
{
    worker_ = std::thread(&AudioSinkController::WorkerLoop, this);
}

AudioSinkController::~AudioSinkController()
{
    (void)Close();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        shutdown_ = true;
        running_ = false;
        sending_ = false;
    }
    eventCond_.notify_all();
    // Join all threads before touching capture_: the worker owns Open/Start/Close.
    if (worker_.joinable()) {
        worker_.join();
    }
    if (captureThread_.joinable()) {
        captureThread_.join();
    }
    if (senderThread_.joinable()) {
        senderThread_.join();
    }
    if (capture_ != nullptr) {
        (void)capture_->Stop();
    }
}

int32_t AudioSinkController::SetMicrophoneAccessCheck(MicrophoneAccessCheck check)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (closed_ || state_ != AudioSinkState::IDLE || !check) {
        return DAUDIO_ERR_PARAM;
    }
    microphoneAccessCheck_ = std::move(check);
    return DAUDIO_OK;
}

int32_t AudioSinkController::SetCaptureFactory(CaptureFactory factory)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (closed_ || state_ != AudioSinkState::IDLE) {
        return DAUDIO_ERR_BUSY;
    }
    captureFactory_ = std::move(factory);
    return DAUDIO_OK;
}

int32_t AudioSinkController::SetTransport(std::shared_ptr<ITransport> transport)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (closed_ || state_ != AudioSinkState::IDLE) {
        return DAUDIO_ERR_BUSY;
    }
    if (transport_ != nullptr) {
        return DAUDIO_ERR_BUSY;
    }
    transport_ = std::move(transport);
    return DAUDIO_OK;
}

int32_t AudioSinkController::OpenControl()
{
    std::shared_ptr<ITransport> transport;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            return DAUDIO_ERR_NOT_OPEN;
        }
        if (controlOpened_) {
            return DAUDIO_OK;
        }
        transport = transport_;
    }
    if (transport == nullptr || transport->OpenControl() != 0) {
        return DAUDIO_ERR_CHANNEL;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    controlOpened_ = true;
    return DAUDIO_OK;
}

void AudioSinkController::OnTransportEvent(const TransportEvent &event)
{
    Event kind = Event::NONE;
    switch (event.type) {
        case EV_OPEN_MIC:
            kind = Event::OPEN;
            break;
        case EV_CLOSE_MIC:
            kind = Event::CLOSE;
            break;
        case EV_PEER_CLOSED:
            kind = Event::PEER_CLOSED;
            break;
        case EV_ERROR:
            kind = Event::TRANSPORT_ERROR;
            break;
        case EV_CTRL_OPENED:
            kind = Event::CTRL_OPENED;
            break;
        default:
            return;
    }
    PostTransportEvent(kind, event);
}

int32_t AudioSinkController::Start(const std::string &peerDevId)
{
    if (ComputeFrameBytes(format_) == 0) {
        return DAUDIO_ERR_PARAM;
    }
    std::unique_lock<std::mutex> lock(mutex_);
    if (shutdown_ || closed_) {
        return DAUDIO_ERR_NOT_OPEN;
    }
    if (state_ != AudioSinkState::IDLE) {
        return DAUDIO_ERR_BUSY;
    }
    // DoStart recreates capture_ under mutex_.
    if (capture_ == nullptr) {
        return DAUDIO_ERR_PARAM;
    }
    std::string peer = peerDevId.empty() ? lastPeerDevId_ : peerDevId;
    if (transport_ != nullptr && peer.empty()) {
        return DAUDIO_ERR_PARAM;
    }
    state_ = AudioSinkState::OPENING;
    lastResult_ = DAUDIO_OK;
    startCompleted_ = false;
    startResult_ = DAUDIO_OK;
    PendingEvent event;
    event.kind = Event::OPEN;
    event.dstDevId = peer;
    events_.push_back(event);
    eventCond_.notify_all();
    if (!doneCond_.wait_for(lock, std::chrono::seconds(CONTROL_WAIT_TIMEOUT_S), [this] {
            return startCompleted_;
        })) {
        return DAUDIO_ERR_TIMEOUT;
    }
    return startResult_;
}

int32_t AudioSinkController::Stop()
{
    std::unique_lock<std::mutex> lock(mutex_);
    if (state_ == AudioSinkState::IDLE) {
        return DAUDIO_ERR_NOT_OPEN;
    }
    if (state_ != AudioSinkState::RUNNING) {
        return DAUDIO_ERR_BUSY;
    }
    state_ = AudioSinkState::CLOSING;
    lastResult_ = DAUDIO_OK;
    PendingEvent event;
    event.kind = Event::CLOSE;
    events_.push_back(event);
    eventCond_.notify_all();
    if (!doneCond_.wait_for(lock, std::chrono::seconds(CONTROL_WAIT_TIMEOUT_S), [this] {
            return state_ == AudioSinkState::IDLE;
        })) {
        // A stalled capture read must not hang the caller; the worker keeps running.
        return DAUDIO_ERR_TIMEOUT;
    }
    return lastResult_;
}

int32_t AudioSinkController::Close()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            return DAUDIO_OK;
        }
        closed_ = true;
    }
    int32_t ret = Stop();
    if (ret == DAUDIO_ERR_NOT_OPEN) {
        ret = DAUDIO_OK;
    }
    std::shared_ptr<ITransport> transport;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        transport = transport_;
    }
    if (transport != nullptr) {
        (void)transport->Close();
    }
    return ret;
}

AudioSinkState AudioSinkController::GetState() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

uint64_t AudioSinkController::FrameCount() const
{
    return frameCount_.load();
}

uint64_t AudioSinkController::SentFrameCount() const
{
    return sentFrames_.load();
}

uint64_t AudioSinkController::SendFailureCount() const
{
    return sendFailures_.load();
}

uint64_t AudioSinkController::QueueDropCount() const
{
    std::shared_ptr<BoundedFrameQueue> queue;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue = queue_;
    }
    return (queue == nullptr) ? 0U : queue->DropCount();
}

size_t AudioSinkController::QueueSize() const
{
    std::shared_ptr<BoundedFrameQueue> queue;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue = queue_;
    }
    return (queue == nullptr) ? 0U : queue->Size();
}

bool AudioSinkController::EnqueueEventLocked(const PendingEvent &event)
{
    constexpr size_t MAX_EVENTS = 32U;
    constexpr size_t RESERVED_EVENTS = 8U;
    constexpr size_t MAX_BYTES = 128U * 1024U;
    const bool terminal = event.kind == Event::CLOSE || event.kind == Event::CAPTURE_ERROR ||
        event.kind == Event::SEND_FAILURE || event.kind == Event::PEER_CLOSED || event.kind == Event::TRANSPORT_ERROR;
    size_t bytes = 0;
    for (const auto &pending : events_) {
        if (pending.kind == event.kind && pending.fromTransport == event.fromTransport &&
            pending.sessionId == event.sessionId && pending.dstDevId == event.dstDevId) {
            return true;
        }
        bytes += pending.content.size() + pending.dstDevId.size();
    }
    const size_t incoming = event.content.size() + event.dstDevId.size();
    if (events_.size() >= (terminal ? MAX_EVENTS : MAX_EVENTS - RESERVED_EVENTS) || incoming > MAX_BYTES ||
        bytes > MAX_BYTES - incoming) {
        // Never lose a stop request because the ordinary queue is saturated.
        if (terminal) {
            emergencyStop_ = true;
        }
        return false;
    }
    events_.push_back(event);
    return true;
}

void AudioSinkController::PostEvent(Event event)
{
    PendingEvent pending;
    pending.kind = event;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (shutdown_ || closed_) {
            return;
        }
        (void)EnqueueEventLocked(pending);
    }
    eventCond_.notify_all();
}

void AudioSinkController::PostTransportEvent(Event event, const TransportEvent &transportEvent)
{
    PendingEvent pending;
    pending.kind = event;
    if ((event == Event::OPEN || event == Event::CLOSE || event == Event::CTRL_OPENED) &&
        (transport_ == nullptr || transportEvent.sessionId == 0 ||
            transport_->GetControlSessionId(transportEvent.dstDevId) != transportEvent.sessionId)) {
        return;
    }
    pending.fromTransport = true;
    pending.sessionId = transportEvent.sessionId;
    pending.content = transportEvent.content;
    pending.dstDevId = transportEvent.dstDevId;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (shutdown_ || closed_) {
            return;
        }
        (void)EnqueueEventLocked(pending);
    }
    eventCond_.notify_all();
}

void AudioSinkController::WorkerLoop()
{
    bool keepRunning = true;
    while (keepRunning) {
        PendingEvent event;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            eventCond_.wait(lock, [this] {
                return shutdown_ || emergencyStop_ || !events_.empty();
            });
            if (emergencyStop_) {
                emergencyStop_ = false;
                event.kind = Event::CLOSE;
            } else if (events_.empty()) {
                keepRunning = false;
                continue;
            } else {
                event = events_.front();
                events_.pop_front();
            }
        }
        switch (event.kind) {
            case Event::OPEN:
                HandleOpenEvent(event);
                break;
            case Event::CLOSE:
                HandleCloseEvent(event);
                break;
            case Event::CAPTURE_ERROR:
                HandleErrorEvent(event, DAUDIO_ERR_TIMEOUT, true);
                break;
            case Event::SEND_FAILURE:
                HandleErrorEvent(event, DAUDIO_ERR_CHANNEL, true);
                break;
            case Event::PEER_CLOSED:
                HandleErrorEvent(event, DAUDIO_ERR_CHANNEL, false);
                break;
            case Event::TRANSPORT_ERROR:
                HandleErrorEvent(event, DAUDIO_ERR_CHANNEL, true);
                break;
            case Event::CTRL_OPENED:
                HandleCtrlOpenedEvent(event);
                break;
            default:
                break;
        }
    }
}

void AudioSinkController::HandleCtrlOpenedEvent(const PendingEvent &event)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == AudioSinkState::IDLE && !event.dstDevId.empty()) {
            lastPeerDevId_ = event.dstDevId;
        }
    }
    // Control replies must target the softbus peer networkId, not the local
    // networkId carried inside the inbound message's dstDevId field.
    NotifyResult(NOTIFY_OPEN_CTRL_RESULT, DAUDIO_OK, event.dstDevId, event.content);
}

void AudioSinkController::HandleOpenEvent(const PendingEvent &event)
{
    auto replyPeer = [this, &event]() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!lastPeerDevId_.empty()) {
            return lastPeerDevId_;
        }
        if (!event.dstDevId.empty()) {
            lastPeerDevId_ = event.dstDevId;
        }
        return lastPeerDevId_;
    };
    if (event.fromTransport) {
        if (transport_ == nullptr || event.sessionId == 0 ||
            transport_->GetControlSessionId(event.dstDevId) != event.sessionId) {
            return;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (state_ != AudioSinkState::IDLE &&
                (capturePeer_ != event.dstDevId || captureSessionId_ != event.sessionId)) {
                return;
            }
        }
        const AudioSinkState state = GetState();
        if (state == AudioSinkState::RUNNING) {
            NotifyResult(NOTIFY_OPEN_MIC_RESULT, DAUDIO_OK, replyPeer(), event.content);
            return;
        }
        if (state != AudioSinkState::IDLE) {
            NotifyResult(NOTIFY_OPEN_MIC_RESULT, DAUDIO_ERR_BUSY, replyPeer(), event.content);
            return;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            state_ = AudioSinkState::OPENING;
            const std::string task = FindJsonValue(event.content, "randomTaskCode");
            lastTaskCode_ = task.empty() ? DEFAULT_TASK_CODE : task;
        }
        const int32_t ret = DoStart(event.dstDevId, event.sessionId);
        CompleteStart(ret);
        NotifyResult(NOTIFY_OPEN_MIC_RESULT, ret, replyPeer(), event.content);
        return;
    }
    const int32_t ret = DoStart(event.dstDevId);
    CompleteStart(ret);
}

void AudioSinkController::HandleCloseEvent(const PendingEvent &event)
{
    if (!event.fromTransport) {
        (void)DoStop(DAUDIO_OK);
        return;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (capturePeer_ != event.dstDevId || captureSessionId_ != event.sessionId) {
            return;
        }
    }
    int32_t result = DAUDIO_OK;
    if (GetState() != AudioSinkState::IDLE) {
        result = DoStop(DAUDIO_OK);
    }
    std::string peer;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        peer = lastPeerDevId_.empty() ? event.dstDevId : lastPeerDevId_;
    }
    NotifyResult(NOTIFY_CLOSE_MIC_RESULT, result, peer, event.content);
}

void AudioSinkController::HandleErrorEvent(const PendingEvent &event, int32_t reason, bool notifyPeer)
{
    if (event.fromTransport) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (event.sessionId == 0 || captureSessionId_ != event.sessionId || capturePeer_ != event.dstDevId) {
            return;
        }
    }
    if (event.fromTransport && !event.dstDevId.empty()) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (lastPeerDevId_.empty()) {
            lastPeerDevId_ = event.dstDevId;
        }
    }
    if (GetState() == AudioSinkState::IDLE) {
        return;
    }
    (void)DoStop(reason);
    if (notifyPeer) {
        NotifyMicClosed(reason);
    }
}

int32_t AudioSinkController::PrepareTransport(const std::string &peerDevId)
{
    if (transport_ == nullptr) {
        return DAUDIO_OK;
    }
    // Re-assert the control server registration at OPEN_MIC time. The
    // enable-time OpenControl can be lost when softbus is restarted by the
    // lite image; without this L2 OpenSession ends in
    // "TransGetPkgNameBySessionName: not found sessionName=EMPTY".
    const int32_t controlRet = transport_->OpenControl();
    if (controlRet != 0) {
        LogText(std::string("[AudioSinkController] ensure control session failed, ret=") + std::to_string(controlRet));
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_CHANNEL);
        return DAUDIO_ERR_CHANNEL;
    }
    LogText("[AudioSinkController] control session ready before OpenData");
    if (peerDevId.empty() || transport_->OpenData(peerDevId) != 0) {
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_CHANNEL);
        return DAUDIO_ERR_CHANNEL;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    lastPeerDevId_ = peerDevId;
    return DAUDIO_OK;
}

int32_t AudioSinkController::OpenCaptureSource()
{
    int32_t ret = DAUDIO_ERR_CAPTURE;
    try {
        ret = capture_->Open(format_);
    } catch (const std::exception &e) {
        LogText(std::string("[AudioSinkController] capture open exception: ") + e.what());
        ret = DAUDIO_ERR_CAPTURE;
    } catch (...) {
        LogText("[AudioSinkController] capture open unknown exception");
        ret = DAUDIO_ERR_CAPTURE;
    }
    return ret;
}

int32_t AudioSinkController::StartCaptureSource()
{
    int32_t ret = DAUDIO_ERR_CAPTURE;
    try {
        ret = capture_->Start();
    } catch (const std::exception &e) {
        LogText(std::string("[AudioSinkController] capture start exception: ") + e.what());
        ret = DAUDIO_ERR_CAPTURE;
    } catch (...) {
        LogText("[AudioSinkController] capture start unknown exception");
        ret = DAUDIO_ERR_CAPTURE;
    }
    return ret;
}

int32_t AudioSinkController::FinalizeStart()
{
    bool shouldRun = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        shouldRun = !shutdown_ && !closed_;
        running_ = shouldRun;
    }
    if (!shouldRun) {
        (void)capture_->Stop();
        (void)capture_->Close();
        if (transport_ != nullptr) {
            (void)transport_->CloseData();
        }
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_NOT_OPEN);
        return DAUDIO_ERR_NOT_OPEN;
    }
    if (transport_ != nullptr) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_ = std::make_shared<BoundedFrameQueue>();
        }
        nextSeq_.store(0U);
        sentFrames_.store(0U);
        sendFailures_.store(0U);
        lastLoggedDrops_.store(0U);
        drainMode_.store(false);
        sending_.store(true);
        senderThread_ = std::thread(&AudioSinkController::SenderLoop, this);
    }
    captureThread_ = std::thread(&AudioSinkController::CaptureLoop, this);
    SetStateAndNotify(AudioSinkState::RUNNING, DAUDIO_OK);
    return DAUDIO_OK;
}

bool AudioSinkController::CheckMicrophoneAccess(const std::string &peerDevId, uint64_t &sessionId)
{
    MicrophoneAccessCheck check;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        check = microphoneAccessCheck_;
    }
    auto currentSession = [this, &peerDevId, &sessionId]() {
        if (transport_ == nullptr) {
            return sessionId == 0;
        }
        const uint64_t current = transport_->GetControlSessionId(peerDevId);
        if (sessionId == 0) {
            sessionId = current;
        }
        return sessionId != 0 && current == sessionId;
    };
    if (!currentSession()) {
        return false;
    }
    bool granted = false;
    try {
        granted = !peerDevId.empty() && check && check(peerDevId);
    } catch (...) {
        // An unavailable authorization provider must fail closed.
    }
    if (!granted || !currentSession()) {
        LogText("[AudioSinkController] microphone authorization denied");
        return false;
    }
    return true;
}

int32_t AudioSinkController::DoStart(const std::string &peerDevId, uint64_t sessionId)
{
    std::shared_ptr<ICaptureSource> capture;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (captureFactory_) {
            capture_ = captureFactory_();
        }
        capture = capture_;
    }
    if (capture == nullptr) {
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_PARAM);
        return DAUDIO_ERR_PARAM;
    }
    if (!CheckMicrophoneAccess(peerDevId, sessionId)) {
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_PERMISSION);
        return DAUDIO_ERR_PERMISSION;
    }
    LogText("[AudioSinkController] microphone authorization granted");
    const int32_t transportRet = PrepareTransport(peerDevId);
    if (transportRet != DAUDIO_OK) {
        return transportRet;
    }
    const int32_t openRet = OpenCaptureSource();
    if (openRet != DAUDIO_OK) {
        if (transport_ != nullptr) {
            (void)transport_->CloseData();
        }
        SetStateAndNotify(AudioSinkState::IDLE, openRet);
        return openRet;
    }
    return StartAuthorizedCapture(peerDevId, sessionId, capture);
}

int32_t AudioSinkController::StartAuthorizedCapture(
    const std::string &peerDevId, uint64_t sessionId, const std::shared_ptr<ICaptureSource> &capture)
{
    auto currentSession = [this, &peerDevId, &sessionId]() {
        return transport_ == nullptr ? sessionId == 0
                                     : sessionId != 0 && transport_->GetControlSessionId(peerDevId) == sessionId;
    };
    if (!currentSession()) {
        (void)capture->Close();
        if (transport_ != nullptr) {
            (void)transport_->CloseData();
        }
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_PERMISSION);
        return DAUDIO_ERR_PERMISSION;
    }
    const int32_t startRet = StartCaptureSource();
    if (startRet != DAUDIO_OK) {
        (void)capture->Close();
        if (transport_ != nullptr) {
            (void)transport_->CloseData();
        }
        SetStateAndNotify(AudioSinkState::IDLE, startRet);
        return startRet;
    }
    if (!currentSession()) {
        (void)capture->Stop();
        (void)capture->Close();
        if (transport_ != nullptr) {
            (void)transport_->CloseData();
        }
        SetStateAndNotify(AudioSinkState::IDLE, DAUDIO_ERR_PERMISSION);
        return DAUDIO_ERR_PERMISSION;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        capturePeer_ = peerDevId;
        captureSessionId_ = sessionId;
    }
    return FinalizeStart();
}

void AudioSinkController::StopSender()
{
    if (senderThread_.joinable()) {
        sending_.store(false);
        if (queue_ != nullptr) {
            queue_->Stop();
        }
        senderThread_.join();
    }
    drainMode_.store(false);
    sending_.store(false);
}

int32_t AudioSinkController::DoStop(int32_t reason)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == AudioSinkState::IDLE) {
            return DAUDIO_ERR_NOT_OPEN;
        }
        state_ = AudioSinkState::CLOSING;
    }
    running_ = false;
    // Keep capture producing until the in-flight blocking read has returned.
    // The loop observes running_ before issuing another read.
    if (captureThread_.joinable()) {
        captureThread_.join();
    }
    LogText("[AudioSinkController] DoStop: capture reader joined");
    LogText(std::string("[AudioSinkController] DoStop: stopping capture, reason=") + std::to_string(reason));
    const int32_t stopResult = (capture_ != nullptr) ? capture_->Stop() : DAUDIO_ERR_NOT_OPEN;
    LogText(std::string("[AudioSinkController] DoStop: capture_Stop ret=") + std::to_string(stopResult));
    StopSender();
    const int32_t closeResult = (capture_ != nullptr) ? capture_->Close() : DAUDIO_ERR_NOT_OPEN;
    LogText(std::string("[AudioSinkController] DoStop: capture_Close ret=") + std::to_string(closeResult));
    if (transport_ != nullptr) {
        (void)transport_->CloseData();
        LogText("[AudioSinkController] DoStop: transport_CloseData done");
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_ != nullptr) {
            queue_->Stop();
            queue_->Clear();
            queue_.reset();
        }
    }
    int32_t result = reason;
    if (result == DAUDIO_OK) {
        result = (stopResult != DAUDIO_OK) ? stopResult : closeResult;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        capturePeer_.clear();
        captureSessionId_ = 0;
    }
    SetStateAndNotify(AudioSinkState::IDLE, result);
    return result;
}

void AudioSinkController::CaptureLoop()
{
    const size_t frameBytes = ComputeFrameBytes(format_);
    if (frameBytes == 0U) {
        return;
    }
    // The lite AudioCapturerClient rejects any AudioCapServer surface buffer whose
    // payload is larger than the user buffer ("input buffer size too small"; the
    // server surface chunk is 4096/8192). Read with a large buffer and split the
    // returned PCM into fixed 20 ms frames for the wire encoder/queue.
    constexpr size_t CAPTURE_READ_BYTES = 64U * 1024U;
    std::vector<uint8_t> readBuffer(CAPTURE_READ_BYTES, 0);
    std::vector<uint8_t> pending;
    pending.reserve(frameBytes * 2U);
    uint32_t timeoutCount = 0;
    while (running_.load()) {
        size_t read = 0;
        const int32_t ret = capture_->ReadFrame(readBuffer.data(), readBuffer.size(), read);
        // A stop request lets the current read finish, but its result must not
        // enqueue more frames after running_ has been cleared.
        if (!running_.load()) {
            break;
        }
        if (ret == DAUDIO_OK) {
            timeoutCount = 0;
            const size_t copyLen = (read > readBuffer.size()) ? readBuffer.size() : read;
            if (copyLen > 0U) {
                pending.insert(pending.end(), readBuffer.begin(), readBuffer.begin() + copyLen);
            }
            PushPendingFrames(pending, frameBytes);
            continue;
        }
        if (ret == DAUDIO_ERR_TIMEOUT) {
            ++timeoutCount;
            if (timeoutCount >= READ_TIMEOUT_THRESHOLD) {
                PostEvent(Event::CAPTURE_ERROR);
                return;
            }
            continue;
        }
        timeoutCount = 0;
        std::this_thread::sleep_for(std::chrono::milliseconds(SLOW_READ_RETRY_MS));
    }
}

void AudioSinkController::PushPendingFrames(std::vector<uint8_t> &pending, size_t frameBytes)
{
    while (running_.load() && pending.size() >= frameBytes) {
        frameCount_.fetch_add(1);
        std::shared_ptr<BoundedFrameQueue> queue;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue = queue_;
        }
        if (transport_ != nullptr && queue != nullptr) {
            if (queue->Push(pending.data(), frameBytes, NowUs(), nextSeq_.fetch_add(1)) == QUEUE_OK) {
                LogQueueDropProgress(queue);
            }
        }
        pending.erase(pending.begin(), pending.begin() + frameBytes);
    }
}

void AudioSinkController::LogQueueDropProgress(const std::shared_ptr<BoundedFrameQueue> &queue)
{
    const uint64_t drops = queue->DropCount();
    const uint64_t last = lastLoggedDrops_.load();
    if (drops / 100U > last / 100U) {
        lastLoggedDrops_.store(drops);
        LogText(
            std::string("[AudioSinkController] audio frame queue full, drop oldest, drops=") + std::to_string(drops));
    }
}

void AudioSinkController::SenderLoop()
{
    uint32_t drained = 0U;
    bool keepSending = true;
    while (keepSending) {
        const bool draining = drainMode_.load();
        if (!sending_.load() && !draining) {
            break;
        }
        AudioFrame frame;
        const int32_t pop = queue_->Pop(frame, POP_TIMEOUT_MS);
        if (pop == QUEUE_OK) {
            keepSending = SendOneFrame(frame, draining, drained);
            continue;
        }
        if (pop == QUEUE_ERR_STOPPED) {
            break;
        }
        if (draining) {
            break;
        }
        keepSending = sending_.load();
    }
    sending_.store(false);
}

bool AudioSinkController::SendOneFrame(const AudioFrame &frame, bool draining, uint32_t &drained)
{
    std::vector<uint8_t> payload;
    std::string ext;
    const int32_t encode =
        WireEncoder().EncodeFrame(frame.payload.data(), frame.payload.size(), frame.ptsUs, frame.seq, payload, ext);
    if (encode != WIRE_OK) {
        return HandleEncodeFailure(draining);
    }
    const int32_t send = transport_->SendFrame(payload.data(), payload.size(), ext, frame.ptsUs, frame.seq);
    if (send == 0) {
        sendFailures_.store(0U);
        sentFrames_.fetch_add(1);
    } else if (!draining && !HandleSendFailure()) {
        return false;
    }
    return !(draining && ++drained >= DRAIN_MAX_FRAMES);
}

bool AudioSinkController::HandleEncodeFailure(bool draining)
{
    if (draining || ++sendFailures_ < SEND_FAILURE_THRESHOLD) {
        return true;
    }
    LogText("[AudioSinkController] encode failed threshold reached");
    sending_.store(false);
    PostEvent(Event::SEND_FAILURE);
    return false;
}

bool AudioSinkController::HandleSendFailure()
{
    const uint64_t failures = sendFailures_.fetch_add(1) + 1U;
    LogText(std::string("[AudioSinkController] send frame failed, consecutive=") + std::to_string(failures));
    if (failures < SEND_FAILURE_THRESHOLD) {
        return true;
    }
    LogText("[AudioSinkController] send failed threshold reached, stop capture and report MIC_CLOSED");
    sending_.store(false);
    PostEvent(Event::SEND_FAILURE);
    return false;
}

void AudioSinkController::CompleteStart(int32_t result)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        startCompleted_ = true;
        startResult_ = result;
    }
    doneCond_.notify_all();
}

void AudioSinkController::SetStateAndNotify(AudioSinkState state, int32_t result)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = state;
        lastResult_ = result;
    }
    doneCond_.notify_all();
}

void AudioSinkController::NotifyResult(
    uint32_t type, int32_t result, const std::string &dstDevId, const std::string &content)
{
    std::shared_ptr<ITransport> transport;
    std::string taskCode;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        transport = transport_;
        taskCode = FindJsonValue(content, "randomTaskCode");
        if (taskCode.empty()) {
            taskCode = lastTaskCode_;
        }
    }
    if (transport == nullptr || dstDevId.empty()) {
        LogText(std::string("[AudioSinkController] notify type=") + std::to_string(type) + " skipped transport=" +
            std::to_string(transport == nullptr ? 0 : 1) + " dstEmpty=" + std::to_string(dstDevId.empty() ? 1 : 0));
        return;
    }
    if (taskCode.empty()) {
        taskCode = DEFAULT_TASK_CODE;
    }
    std::string dhId = FindJsonValue(content, "dhId");
    if (dhId.empty()) {
        dhId = DH_ID_MIC;
    }
    std::string json = "{\"dhId\":\"" + dhId + "\",\"result\":" + std::to_string(result) +
        ",\"eventType\":" + std::to_string(type) + ",\"randomTaskCode\":\"" + taskCode + "\"}";
    const int32_t sendRet = transport->SendBytes(type, json, dstDevId);
    LogText(std::string("[AudioSinkController] notify type=") + std::to_string(type) + " dhId=" + dhId + " result=" +
        std::to_string(result) + " ret=" + std::to_string(sendRet) + " dstLen=" + std::to_string(dstDevId.size()));
}

void AudioSinkController::NotifyMicClosed(int32_t reason)
{
    std::string peer;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        peer = lastPeerDevId_;
    }
    NotifyResult(MIC_CLOSED, reason, peer, std::string());
}
} // namespace DistributedHardware
} // namespace OHOS
