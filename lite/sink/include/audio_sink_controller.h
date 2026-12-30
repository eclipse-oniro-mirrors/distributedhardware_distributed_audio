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

#ifndef OHOS_AUDIO_SINK_CONTROLLER_H
#define OHOS_AUDIO_SINK_CONTROLLER_H

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "daudio_sink_lite_common.h"
#include "microphone_access_policy.h"

namespace OHOS {
namespace DistributedHardware {
class BoundedFrameQueue;
struct AudioFrame;
class ITransport;
struct TransportEvent;

enum class AudioSinkState : int32_t { IDLE = 0, OPENING = 1, RUNNING = 2, CLOSING = 3 };

/*
 * Audio sink controller: single owner of the IDLE/OPENING/RUNNING/CLOSING
 * state machine, the ICaptureSource, the bounded frame queue and the
 * transport/threads.
 *
 * Thread model:
 * - OnTransportEvent (CtrlRx): only enqueues the event, never does work.
 * - WorkerLoop: serializes every state transition.
 * - CaptureLoop: blocking ReadFrame -> queue Push (or discard without transport).
 * - SenderLoop: queue Pop -> WireEncoder -> SendFrame.
 *
 * SR-5 mode (no transport injected): capture frames are counted and discarded,
 * preserving the SR-5 behavior and anchors. SR-6 mode (transport injected):
 * full queue/sender pipeline with drain-on-stop.
 */
class AudioSinkController final {
  public:
    explicit AudioSinkController(
        std::shared_ptr<ICaptureSource> capture, const CaptureFormat &format = CaptureFormat());
    ~AudioSinkController();
    AudioSinkController(const AudioSinkController &) = delete;
    AudioSinkController &operator=(const AudioSinkController &) = delete;

    using CaptureFactory = std::function<std::shared_ptr<ICaptureSource>()>;

    // Recreates the capture source on every Start (Close is terminal per the
    // SR-5 ICaptureSource contract, while SR-6 supports repeated open/close).
    int32_t SetCaptureFactory(CaptureFactory factory);
    int32_t SetTransport(std::shared_ptr<ITransport> transport);
    int32_t SetMicrophoneAccessCheck(MicrophoneAccessCheck check);
    int32_t OpenControl();
    void OnTransportEvent(const TransportEvent &event);

    // Synchronous control entry. Start opens the data channel (when a transport
    // is injected), capture and sender threads. Duplicate Start -> BUSY.
    int32_t Start(const std::string &peerDevId = std::string());

    // Synchronous control entry. Stop capture, drain <=16 frames, stop sender,
    // close the data channel. Returns NOT_OPEN when not running.
    int32_t Stop();

    // Idempotent full close: Stop + close the transport (control and data).
    int32_t Close();

    AudioSinkState GetState() const;
    uint64_t FrameCount() const;
    uint64_t SentFrameCount() const;
    uint64_t SendFailureCount() const;
    uint64_t QueueDropCount() const;
    size_t QueueSize() const;

  private:
    friend class AudioSinkSecurityTest;
    enum class Event : int32_t {
        NONE = 0,
        OPEN = 1,
        CLOSE = 2,
        CAPTURE_ERROR = 3,
        SEND_FAILURE = 4,
        PEER_CLOSED = 5,
        TRANSPORT_ERROR = 6,
        CTRL_OPENED = 7
    };

    struct PendingEvent {
        Event kind = Event::NONE;
        bool fromTransport = false;
        uint64_t sessionId = 0;
        std::string content;
        std::string dstDevId;
    };

    bool EnqueueEventLocked(const PendingEvent &event);
    void PostEvent(Event event);
    void PostTransportEvent(Event event, const TransportEvent &transportEvent);
    void WorkerLoop();
    int32_t DoStart(const std::string &peerDevId, uint64_t sessionId = 0);
    int32_t DoStop(int32_t reason);
    bool CheckMicrophoneAccess(const std::string &peerDevId, uint64_t &sessionId);
    void StopSender();
    int32_t StartAuthorizedCapture(
        const std::string &peerDevId, uint64_t sessionId, const std::shared_ptr<ICaptureSource> &capture);
    void CaptureLoop();
    void SenderLoop();
    void HandleCtrlOpenedEvent(const PendingEvent &event);
    void HandleOpenEvent(const PendingEvent &event);
    void HandleCloseEvent(const PendingEvent &event);
    void HandleErrorEvent(const PendingEvent &event, int32_t reason, bool notifyPeer);
    void CompleteStart(int32_t result);
    void SetStateAndNotify(AudioSinkState state, int32_t result);
    void NotifyResult(uint32_t type, int32_t result, const std::string &dstDevId, const std::string &content);
    void NotifyMicClosed(int32_t reason);
    int32_t PrepareTransport(const std::string &peerDevId);
    int32_t OpenCaptureSource();
    int32_t StartCaptureSource();
    int32_t FinalizeStart();
    void PushPendingFrames(std::vector<uint8_t> &pending, size_t frameBytes);
    void LogQueueDropProgress(const std::shared_ptr<BoundedFrameQueue> &queue);
    bool SendOneFrame(const AudioFrame &frame, bool draining, uint32_t &drained);
    bool HandleEncodeFailure(bool draining);
    bool HandleSendFailure();

    std::shared_ptr<ICaptureSource> capture_;
    CaptureFactory captureFactory_;
    MicrophoneAccessCheck microphoneAccessCheck_;
    std::shared_ptr<ITransport> transport_;
    std::shared_ptr<BoundedFrameQueue> queue_;
    CaptureFormat format_;
    std::string lastPeerDevId_;
    std::string lastTaskCode_;
    std::string capturePeer_;
    uint64_t captureSessionId_ = 0;
    bool emergencyStop_ = false;

    mutable std::mutex mutex_;
    std::condition_variable eventCond_;
    std::condition_variable doneCond_;
    std::deque<PendingEvent> events_;
    AudioSinkState state_ = AudioSinkState::IDLE;
    int32_t lastResult_ = DAUDIO_OK;
    bool startCompleted_ = false;
    int32_t startResult_ = DAUDIO_OK;
    bool shutdown_ = false;
    bool closed_ = false;
    bool controlOpened_ = false;

    std::thread worker_;
    std::thread captureThread_;
    std::thread senderThread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> sending_{false};
    std::atomic<bool> drainMode_{false};
    std::atomic<uint64_t> frameCount_{0};
    std::atomic<uint64_t> sentFrames_{0};
    std::atomic<uint64_t> sendFailures_{0};
    std::atomic<uint64_t> lastLoggedDrops_{0};
    std::atomic<uint32_t> nextSeq_{0};
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_AUDIO_SINK_CONTROLLER_H