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

#include "softbus_transport.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <limits>
#include <map>
#include <utility>

#include "control_listener.h"
#include "session.h"
#include "socket.h"
#include "softbus_error_code.h"
#include "wire_encoder.h"

// lite dsoftbus may leave PeerSocketInfo.networkId empty on the server side.
// Query the accepted session for the real peer; keep it weak so the host unit
// test (which links no softbus client) still builds.
extern "C" int GetPeerDeviceId(int sessionId, char *networkId, unsigned int len) __attribute__((weak));

namespace OHOS {
namespace DistributedHardware {
namespace {
std::mutex g_callbackMutex;
std::map<int32_t, SocketCallbacks> g_callbacks;
// Listen() registers the server callback under the listen fd, but lite dsoftbus
// dispatches OnBind/OnBytes/OnShutdown with the accepted sessionId, which is a
// different key. Keep the single listen registration for that fallback lookup.
std::map<int32_t, SocketCallbacks> g_listenCallbacks;
// listen fd -> accepted control sessionId, used to send control replies.
std::map<int32_t, int32_t> g_acceptedControlSessions;

using GetPeerDeviceIdFn = int (*)(int, char *, unsigned int);
GetPeerDeviceIdFn g_getPeerDeviceId = GetPeerDeviceId;

// Resolve the peer networkId from the accepted session. This is the same value
// the transport must use for 5, 25 and OpenData/SendFrame routing.
std::string ResolveSessionPeer(int32_t sessionSocket)
{
    if (sessionSocket < 0 || g_getPeerDeviceId == nullptr) {
        return std::string();
    }
    char peer[128] = {0};
    const int32_t ret = g_getPeerDeviceId(sessionSocket, peer, sizeof(peer));
    if (ret != 0) {
        return std::string();
    }
    return std::string(peer);
}

// Called under g_callbackMutex; release/Close take only inflight->mutex.
void CountInflightCopy(const SocketCallbacks &callbacks)
{
    if (callbacks.inflight != nullptr) {
        std::lock_guard<std::mutex> lock(callbacks.inflight->mutex);
        ++callbacks.inflight->count;
    }
}

class InflightRelease final {
public:
    explicit InflightRelease(const std::shared_ptr<CallbackInflight> &inflight) : inflight_(inflight) {}
    InflightRelease(const InflightRelease &) = delete;
    InflightRelease &operator=(const InflightRelease &) = delete;
    ~InflightRelease()
    {
        if (inflight_ != nullptr) {
            std::lock_guard<std::mutex> lock(inflight_->mutex);
            --inflight_->count;
            inflight_->cond.notify_all();
        }
    }
private:
    std::shared_ptr<CallbackInflight> inflight_;
};

bool FindCallbacks(int32_t socket, SocketCallbacks &callbacks, int32_t &matchedSocket)
{
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    auto iter = g_callbacks.find(socket);
    if (iter != g_callbacks.end()) {
        callbacks = iter->second;
        matchedSocket = socket;
        CountInflightCopy(callbacks);
        return true;
    }
    if (g_listenCallbacks.size() == 1U) {
        auto listenIter = g_listenCallbacks.begin();
        callbacks = listenIter->second;
        matchedSocket = listenIter->first;
        CountInflightCopy(callbacks);
        return true;
    }
    matchedSocket = -1;
    return false;
}

void RegisterCallbacks(int32_t socket, const SocketCallbacks &callbacks)
{
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_callbacks[socket] = callbacks;
}

void RegisterListenCallbacks(int32_t socket, const SocketCallbacks &callbacks)
{
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_listenCallbacks[socket] = callbacks;
}

void RecordAcceptedControlSession(int32_t listenSocket, int32_t sessionSocket)
{
    if (listenSocket < 0 || sessionSocket < 0 || listenSocket == sessionSocket) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_acceptedControlSessions[listenSocket] = sessionSocket;
}

void ClearAcceptedControlSession(int32_t listenSocket)
{
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_acceptedControlSessions.erase(listenSocket);
}

int32_t ResolveControlSendSocket(int32_t listenSocket)
{
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    auto iter = g_acceptedControlSessions.find(listenSocket);
    return (iter == g_acceptedControlSessions.end()) ? listenSocket : iter->second;
}

bool HasAcceptedControlSession(int32_t listenSocket)
{
    if (listenSocket < 0) {
        return false;
    }
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    return g_acceptedControlSessions.find(listenSocket) != g_acceptedControlSessions.end();
}

void UnregisterCallbacks(int32_t socket)
{
    std::lock_guard<std::mutex> lock(g_callbackMutex);
    g_callbacks.erase(socket);
    g_listenCallbacks.erase(socket);
    g_acceptedControlSessions.erase(socket);
}

void OnBindCallback(int32_t socket, PeerSocketInfo info)
{
    SocketCallbacks callbacks;
    int32_t matchedSocket = -1;
    if (!FindCallbacks(socket, callbacks, matchedSocket)) {
        (void)std::fprintf(stderr, "[SoftbusTransport] OnBind miss, sessionId=%d\n", socket);
        return;
    }
    InflightRelease release(callbacks.inflight);
    if (!callbacks.onBind) {
        return;
    }
    if (matchedSocket != socket) {
        RecordAcceptedControlSession(matchedSocket, socket);
    }
    std::string peerNetworkId = (info.networkId == nullptr) ? std::string() : std::string(info.networkId);
    if (peerNetworkId.empty()) {
        peerNetworkId = ResolveSessionPeer(socket);
    }
    (void)std::fprintf(stderr,
        "[SoftbusTransport] OnBind sessionId=%d listenSocket=%d peerLen=%zu\n",
        socket, matchedSocket, peerNetworkId.size());
    callbacks.onBind(socket, peerNetworkId, static_cast<int32_t>(info.dataType));
}

void OnShutdownCallback(int32_t socket, ShutdownReason reason)
{
    SocketCallbacks callbacks;
    int32_t matchedSocket = -1;
    if (!FindCallbacks(socket, callbacks, matchedSocket)) {
        return;
    }
    InflightRelease release(callbacks.inflight);
    if (matchedSocket == socket) {
        UnregisterCallbacks(socket);
    } else {
        ClearAcceptedControlSession(matchedSocket);
    }
    if (callbacks.onShutdown) {
        callbacks.onShutdown(socket, static_cast<int32_t>(reason));
    }
}

void OnBytesCallback(int32_t socket, const void *data, uint32_t dataLen)
{
    SocketCallbacks callbacks;
    int32_t matchedSocket = -1;
    if (!FindCallbacks(socket, callbacks, matchedSocket)) {
        return;
    }
    InflightRelease release(callbacks.inflight);
    if (!callbacks.onBytes) {
        return;
    }
    if (matchedSocket != socket) {
        RecordAcceptedControlSession(matchedSocket, socket);
    }
    callbacks.onBytes(socket, reinterpret_cast<const uint8_t *>(data), static_cast<size_t>(dataLen));
}

void OnErrorCallback(int32_t socket, int32_t errorCode)
{
    SocketCallbacks callbacks;
    int32_t matchedSocket = -1;
    if (!FindCallbacks(socket, callbacks, matchedSocket)) {
        return;
    }
    InflightRelease release(callbacks.inflight);
    if (!callbacks.onError) {
        return;
    }
    if (matchedSocket != socket) {
        RecordAcceptedControlSession(matchedSocket, socket);
    }
    callbacks.onError(socket, errorCode);
}

ISocketListener &GetSocketListener()
{
    static ISocketListener listener = []() {
        ISocketListener value{};
        value.OnBind = OnBindCallback;
        value.OnShutdown = OnShutdownCallback;
        value.OnBytes = OnBytesCallback;
        value.OnError = OnErrorCallback;
        return value;
    }();
    return listener;
}

const QosTV g_qos[] = {
    { QOS_TYPE_MIN_BW, TRANSPORT_QOS_MIN_BW },
    { QOS_TYPE_MAX_LATENCY, TRANSPORT_QOS_MAX_LATENCY },
    { QOS_TYPE_MIN_LATENCY, TRANSPORT_QOS_MIN_LATENCY },
};
constexpr uint32_t QOS_COUNT = static_cast<uint32_t>(sizeof(g_qos) / sizeof(g_qos[0]));

class DsoftbusSocket final : public ITransportSocket {
public:
    int32_t Create(const SocketParams &params) override
    {
        if (params.name.empty() || params.pkgName.empty()) {
            (void)std::fprintf(stderr,
                "[SoftbusTransport] create socket rejected, sessionName empty=%d, pkgName empty=%d\n",
                params.name.empty() ? 1 : 0, params.pkgName.empty() ? 1 : 0);
            return -1;
        }
        SocketInfo info{};
        info.name = const_cast<char *>(params.name.c_str());
        info.peerName = params.peerName.empty() ? nullptr : const_cast<char *>(params.peerName.c_str());
        info.peerNetworkId = params.peerNetworkId.empty() ? nullptr :
            const_cast<char *>(params.peerNetworkId.c_str());
        info.pkgName = const_cast<char *>(params.pkgName.c_str());
        info.dataType = static_cast<TransDataType>(params.dataType);
        return ::Socket(info);
    }

    int32_t Listen(int32_t socket, const SocketCallbacks &callbacks) override
    {
        RegisterCallbacks(socket, callbacks);
        RegisterListenCallbacks(socket, callbacks);
        const int32_t ret = ::Listen(socket, g_qos, QOS_COUNT, &GetSocketListener());
        if (ret != SOFTBUS_OK) {
            UnregisterCallbacks(socket);
        }
        return ret;
    }

    int32_t Bind(int32_t socket, const SocketCallbacks &callbacks) override
    {
        RegisterCallbacks(socket, callbacks);
        const int32_t ret = ::Bind(socket, g_qos, QOS_COUNT, &GetSocketListener());
        if (ret != SOFTBUS_OK) {
            UnregisterCallbacks(socket);
        }
        return ret;
    }

    int32_t SendBytes(int32_t socket, const void *data, uint32_t len) override
    {
        return ::SendBytes(socket, data, len);
    }

    int32_t SendStream(int32_t socket, const uint8_t *payload, size_t len,
        const std::string &ext) override
    {
        StreamData data{};
        data.buf = const_cast<char *>(reinterpret_cast<const char *>(payload));
        data.bufLen = static_cast<int32_t>(len);
        StreamData extData{};
        extData.buf = const_cast<char *>(ext.c_str());
        extData.bufLen = static_cast<int32_t>(ext.size());
        StreamFrameInfo info{};
        return ::SendStream(socket, &data, &extData, &info);
    }

    void Shutdown(int32_t socket) override
    {
        UnregisterCallbacks(socket);
        ::Shutdown(socket);
    }
};

TransportEvent MakeSimpleEvent(TransportEventType type, int32_t errorCode)
{
    TransportEvent event;
    event.type = type;
    event.errorCode = errorCode;
    return event;
}
} // namespace

SoftbusTransport::SoftbusTransport(TransportEventCallback callback,
    std::shared_ptr<ITransportSocket> socket,
    NetworkIdProvider netIdProvider,
    const ControlRetryPolicy &retryPolicy)
    : callback_(std::move(callback)),
      socket_(socket == nullptr ? std::make_shared<DsoftbusSocket>() : std::move(socket)),
      netIdProvider_(std::move(netIdProvider)),
      retryPolicy_(retryPolicy)
{
    reassertThread_ = std::thread(&SoftbusTransport::ReassertLoop, this);
}

SoftbusTransport::~SoftbusTransport()
{
    Close();
}

void SoftbusTransport::SetExpectedNetworkId(const std::string &networkId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    expectedNetworkId_ = networkId;
}

bool SoftbusTransport::IsControlOpen() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return controlSocket_ >= 0;
}

std::string SoftbusTransport::ResolveNetworkId() const
{
    NetworkIdProvider provider;
    std::string expected;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        provider = netIdProvider_;
        expected = expectedNetworkId_;
    }
    if (!provider) {
        return expected;
    }
    return provider();
}

int32_t SoftbusTransport::OpenControl()
{
    const int32_t ret = OpenControlAttempt(1U);
    if (ret != TRANSPORT_OK && ret != TRANSPORT_ERR_PARAM) {
        RequestControlReopen();
    }
    return ret;
}

void SoftbusTransport::ClearOpeningControl()
{
    std::lock_guard<std::mutex> lock(mutex_);
    openingControl_ = false;
}

bool SoftbusTransport::IsExpectedNetid(const std::string &netid, const std::string &expectedNetId)
{
    return expectedNetId.empty() || (!netid.empty() && netid == expectedNetId);
}

int32_t SoftbusTransport::CreateControlListenSocket(const std::string &controlName,
    const std::string &netid, uint32_t attempt)
{
    SocketParams params;
    params.name = controlName;
    params.pkgName = TRANSPORT_PKG_NAME;
    params.dataType = TRANSPORT_DATA_TYPE_BYTES;
    const int32_t socket = socket_->Create(params);
    if (socket < 0) {
        (void)std::fprintf(stderr,
            "[SoftbusTransport] control listen attempt=%u sessionName=%s netid=%s ret=%d create failed\n",
            attempt, controlName.c_str(), netid.c_str(), TRANSPORT_ERR_CHANNEL);
        return TRANSPORT_ERR_CHANNEL;
    }
    return socket;
}

int32_t SoftbusTransport::OpenControlAttempt(uint32_t attempt)
{
    std::string controlName;
    std::string expectedNetId;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (controlSocket_ >= 0) {
            return TRANSPORT_OK;
        }
        if (openingControl_) {
            return TRANSPORT_ERR_CHANNEL;
        }
        openingControl_ = true;
        controlName = controlName_;
        expectedNetId = expectedNetworkId_;
    }

    const std::string netid = ResolveNetworkId();
    if (!IsExpectedNetid(netid, expectedNetId)) {
        (void)std::fprintf(stderr,
            "[SoftbusTransport] control listen attempt=%u sessionName=%s netid=%s "
            "expectedNetid=%s ret=%d ERROR netid mismatch, refuse listen\n",
            attempt, controlName.c_str(), netid.c_str(), expectedNetId.c_str(), TRANSPORT_ERR_PARAM);
        ClearOpeningControl();
        return TRANSPORT_ERR_PARAM;
    }
    const int32_t socket = CreateControlListenSocket(controlName, netid, attempt);
    if (socket < 0) {
        ClearOpeningControl();
        return TRANSPORT_ERR_CHANNEL;
    }
    const SocketCallbacks callbacks = MakeControlCallbacks();
    const int32_t ret = socket_->Listen(socket, callbacks);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        openingControl_ = false;
        if (ret == 0) {
            controlSocket_ = socket;
        }
    }
    if (ret != 0) {
        (void)std::fprintf(stderr,
            "[SoftbusTransport] control listen attempt=%u sessionName=%s netid=%s ret=%d failed\n",
            attempt, controlName.c_str(), netid.c_str(), ret);
        socket_->Shutdown(socket);
        return TRANSPORT_ERR_CHANNEL;
    }
    (void)std::fprintf(stderr,
        "[SoftbusTransport] control listen attempt=%u sessionName=%s netid=%s ret=0 success, socket=%d\n",
        attempt, controlName.c_str(), netid.c_str(), socket);
    return TRANSPORT_OK;
}

SocketCallbacks SoftbusTransport::MakeControlCallbacks()
{
    SocketCallbacks callbacks;
    callbacks.inflight = inflight_;
    callbacks.onBind = [this](int32_t id, const std::string &peerNetworkId, int32_t dataType) {
        (void)dataType;
        HandleControlBind(id, peerNetworkId);
    };
    callbacks.onBytes = [this](int32_t id, const uint8_t *data, size_t len) {
        HandleControlBytes(id, data, len);
    };
    callbacks.onShutdown = [this](int32_t id, int32_t reason) {
        HandleShutdown(id, reason);
    };
    callbacks.onError = [this](int32_t id, int32_t errorCode) {
        HandleError(id, errorCode);
    };
    return callbacks;
}

// T-SR5-89/92: re-assert the control session server without destroying it.
// Create() always calls ServerIpcCreateSessionServer(), so the BUS_NAME entry is
// re-added even if lite softbus silently lost it. The live listen fd is never
// removed before a replacement is already listening; an accepted peer session
// is never disturbed.
int32_t SoftbusTransport::CreateReassertSocket(const std::string &controlName)
{
    SocketParams params;
    params.name = controlName;
    params.pkgName = TRANSPORT_PKG_NAME;
    params.dataType = TRANSPORT_DATA_TYPE_BYTES;
    const int32_t socket = socket_->Create(params);
    if (socket < 0) {
        (void)std::fprintf(stderr,
            "[SoftbusTransport] control reassert create failed sessionName=%s ret=%d\n",
            controlName.c_str(), TRANSPORT_ERR_CHANNEL);
        return TRANSPORT_ERR_CHANNEL;
    }
    return socket;
}

void SoftbusTransport::AdoptReassertedSocket(int32_t oldSocket, int32_t socket, bool &shutdownNew,
    int32_t &shutdownOld)
{
    std::lock_guard<std::mutex> lock(mutex_);
    openingControl_ = false;
    if (!controlPeerDevId_.empty() || HasAcceptedControlSession(controlSocket_)) {
        // A peer bound while re-asserting: keep it, retire only the extra fd.
        shutdownNew = (oldSocket >= 0 && socket != oldSocket);
        return;
    }
    // Retire the old fd only after the replacement is listening; a reused
    // live fd is untouched.
    if (oldSocket >= 0 && socket != oldSocket) {
        shutdownOld = oldSocket;
    }
    controlSocket_ = socket;
}

int32_t SoftbusTransport::ReassertControlServer()
{
    std::string controlName;
    int32_t oldSocket = -1;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closing_ || controlSocket_ < 0) {
            return TRANSPORT_OK;
        }
        if (openingControl_) {
            return TRANSPORT_ERR_PARAM;
        }
        if (!controlPeerDevId_.empty() || HasAcceptedControlSession(controlSocket_)) {
            return TRANSPORT_OK;
        }
        openingControl_ = true;
        controlName = controlName_;
        oldSocket = controlSocket_;
    }

    const int32_t socket = CreateReassertSocket(controlName);
    if (socket < 0) {
        ClearOpeningControl();
        return TRANSPORT_ERR_CHANNEL;
    }

    const bool liveFdReused = (oldSocket >= 0 && socket == oldSocket);
    if (!liveFdReused) {
        const SocketCallbacks callbacks = MakeControlCallbacks();
        const int32_t ret = socket_->Listen(socket, callbacks);
        if (ret != 0) {
            (void)std::fprintf(stderr,
                "[SoftbusTransport] control reassert listen failed sessionName=%s ret=%d\n",
                controlName.c_str(), ret);
            socket_->Shutdown(socket);
            ClearOpeningControl();
            return TRANSPORT_ERR_CHANNEL;
        }
    }

    bool shutdownNew = false;
    int32_t shutdownOld = -1;
    AdoptReassertedSocket(oldSocket, socket, shutdownNew, shutdownOld);
    if (shutdownNew) {
        socket_->Shutdown(socket);
    }
    if (shutdownOld >= 0) {
        socket_->Shutdown(shutdownOld);
    }
    (void)std::fprintf(stderr,
        "[SoftbusTransport] control reassert sessionName=%s socket=%d reused=%d peerArrived=%d\n",
        controlName.c_str(), socket, liveFdReused ? 1 : 0, shutdownNew ? 1 : 0);
    return TRANSPORT_OK;
}

int32_t SoftbusTransport::RefreshControl()
{
    const int32_t ret = ReassertControlServer();
    (void)std::fprintf(stderr, "[SoftbusTransport] control refresh ret=%d\n", ret);
    if (ret != TRANSPORT_OK && ret != TRANSPORT_ERR_PARAM) {
        RequestControlReopen();
    }
    return ret;
}

void SoftbusTransport::ReassertLoop()
{
    bool keepRunning = true;
    while (keepRunning) {
        {
            std::unique_lock<std::mutex> lock(mutex_);
            reassertCond_.wait_for(lock, std::chrono::milliseconds(retryPolicy_.reassertIntervalMs),
                [this]() { return reassertStop_; });
            if (reassertStop_) {
                keepRunning = false;
                continue;
            }
        }
        (void)ReassertControlServer();
    }
}

void SoftbusTransport::RequestControlReopen()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (retryStop_ || retryPending_) {
            return;
        }
        retryPending_ = true;
        retryAttempt_ = 0U;
        if (!retryThread_.joinable()) {
            retryThread_ = std::thread(&SoftbusTransport::ControlRetryLoop, this);
        }
    }
    retryCond_.notify_all();
}

void SoftbusTransport::ControlRetryLoop()
{
    bool keepRunning = true;
    while (keepRunning) {
        keepRunning = RunOneRetryCycle();
    }
}

bool SoftbusTransport::RunOneRetryCycle()
{
    uint32_t attempt = 0U;
    uint32_t maxAttempts = 0U;
    int32_t delayMs = 1000;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        retryCond_.wait(lock, [this]() { return retryStop_ || retryPending_; });
        if (retryStop_) {
            return false;
        }
        if (!retryPending_) {
            return true;
        }
        maxAttempts = retryPolicy_.maxAttempts;
        if (retryAttempt_ >= maxAttempts) {
            retryPending_ = false;
            (void)std::fprintf(stderr,
                "[SoftbusTransport] control reopen gave up after %u attempts\n", maxAttempts);
            return true;
        }
        if (!retryPolicy_.backoffMs.empty()) {
            const size_t index = (retryAttempt_ < retryPolicy_.backoffMs.size()) ?
                retryAttempt_ : (retryPolicy_.backoffMs.size() - 1U);
            delayMs = retryPolicy_.backoffMs[index];
        }
        attempt = retryAttempt_ + 2U;
    }
    {
        std::unique_lock<std::mutex> lock(mutex_);
        if (retryCond_.wait_for(lock, std::chrono::milliseconds(delayMs),
            [this]() { return retryStop_; })) {
            return false;
        }
    }
    const int32_t ret = OpenControlAttempt(attempt);
    HandleRetryResult(ret);
    return true;
}

void SoftbusTransport::HandleRetryResult(int32_t ret)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (retryStop_) {
        return;
    }
    if (ret == TRANSPORT_OK || ret == TRANSPORT_ERR_PARAM) {
        retryPending_ = false;
        retryAttempt_ = 0U;
        if (ret == TRANSPORT_ERR_PARAM) {
            (void)std::fprintf(stderr,
                "[SoftbusTransport] control reopen stopped: netid mismatch is not retryable\n");
        }
        return;
    }
    retryAttempt_++;
    if (retryAttempt_ < retryPolicy_.maxAttempts) {
        return;
    }
    retryPending_ = false;
    (void)std::fprintf(stderr,
        "[SoftbusTransport] control reopen gave up after %u attempts\n", retryPolicy_.maxAttempts);
    retryAttempt_ = 0U;
}

void SoftbusTransport::StopControlRetry()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        retryStop_ = true;
        retryPending_ = false;
    }
    retryCond_.notify_all();
    if (retryThread_.joinable()) {
        retryThread_.join();
    }
}

int32_t SoftbusTransport::CreateDataSocket(const std::string &dataName,
    const std::string &dataPeerName, const std::string &peerDevId)
{
    SocketParams params;
    params.name = dataName;
    params.peerName = dataPeerName;
    params.peerNetworkId = peerDevId;
    params.pkgName = TRANSPORT_PKG_NAME;
    params.dataType = TRANSPORT_DATA_TYPE_VIDEO_STREAM;
    return socket_->Create(params);
}

SocketCallbacks SoftbusTransport::MakeDataCallbacks()
{
    SocketCallbacks callbacks;
    callbacks.inflight = inflight_;
    callbacks.onShutdown = [this](int32_t id, int32_t reason) {
        HandleShutdown(id, reason);
    };
    callbacks.onError = [this](int32_t id, int32_t errorCode) {
        HandleError(id, errorCode);
    };
    return callbacks;
}

int32_t SoftbusTransport::OpenData(const std::string &peerDevId)
{
    if (peerDevId.empty()) {
        return TRANSPORT_ERR_PARAM;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (dataSocket_ >= 0) {
            return (dataPeerDevId_ == peerDevId) ? TRANSPORT_OK : TRANSPORT_ERR_CHANNEL;
        }
        if (openingData_) {
            return TRANSPORT_ERR_CHANNEL;
        }
        openingData_ = true;
    }

    std::string dataName;
    std::string dataPeerName;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        dataName = dataName_;
        dataPeerName = dataPeerName_;
    }
    const int32_t socket = CreateDataSocket(dataName, dataPeerName, peerDevId);
    if (socket < 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        openingData_ = false;
        return TRANSPORT_ERR_CHANNEL;
    }
    const int32_t ret = socket_->Bind(socket, MakeDataCallbacks());

    bool failed = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        openingData_ = false;
        if (ret != 0) {
            failed = true;
        } else {
            dataSocket_ = socket;
            dataPeerDevId_ = peerDevId;
        }
    }
    if (failed) {
        socket_->Shutdown(socket);
        return TRANSPORT_ERR_CHANNEL;
    }
    return TRANSPORT_OK;
}

int32_t SoftbusTransport::SendBytes(uint32_t type, const std::string &content,
    const std::string &dstDevId)
{
    std::string encoded;
    const int32_t encodeRet = WireEncoder().EncodeControl(type, content, dstDevId, encoded);
    if (encodeRet != WIRE_OK) {
        return TRANSPORT_ERR_PARAM;
    }

    int32_t socket = -1;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        socket = controlSocket_;
        if (socket < 0) {
            return TRANSPORT_ERR_NOT_OPEN;
        }
    }
    // Control replies must use the accepted sessionId when it differs from the
    // listen fd; SendBytes() targets the session, not the listening server.
    socket = ResolveControlSendSocket(socket);

    const int32_t ret = socket_->SendBytes(socket, encoded.data(), static_cast<uint32_t>(encoded.size()));
    if (ret != 0) {
        Emit(MakeSimpleEvent(EV_ERROR, TRANSPORT_ERR_CHANNEL));
        return TRANSPORT_ERR_CHANNEL;
    }
    return TRANSPORT_OK;
}

int32_t SoftbusTransport::SendFrame(const uint8_t *payload, size_t len, const std::string &ext,
    int64_t ptsUs, uint32_t seq)
{
    if (payload == nullptr || len == 0U || ext.empty() || ptsUs <= 0) {
        return TRANSPORT_ERR_PARAM;
    }
    if (len > static_cast<size_t>(std::numeric_limits<int32_t>::max()) ||
        ext.size() > static_cast<size_t>(std::numeric_limits<int32_t>::max())) {
        return TRANSPORT_ERR_PARAM;
    }
    (void)seq;

    int32_t socket = -1;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        socket = dataSocket_;
        if (socket < 0) {
            return TRANSPORT_ERR_NOT_OPEN;
        }
    }

    const int32_t ret = socket_->SendStream(socket, payload, len, ext);
    if (ret != 0) {
        Emit(MakeSimpleEvent(EV_ERROR, TRANSPORT_ERR_CHANNEL));
        return TRANSPORT_ERR_CHANNEL;
    }
    return TRANSPORT_OK;
}

int32_t SoftbusTransport::CloseData()
{
    int32_t dataSocket = -1;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        dataSocket = dataSocket_;
        dataSocket_ = -1;
        dataPeerDevId_.clear();
    }
    if (dataSocket >= 0) {
        socket_->Shutdown(dataSocket);
    }
    return TRANSPORT_OK;
}

int32_t SoftbusTransport::Close()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closing_ = true;
    }
    StopControlRetry();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        reassertStop_ = true;
    }
    reassertCond_.notify_all();
    if (reassertThread_.joinable()) {
        reassertThread_.join();
    }

    int32_t controlSocket = -1;
    int32_t dataSocket = -1;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        controlSocket = controlSocket_;
        dataSocket = dataSocket_;
        controlSocket_ = -1;
        dataSocket_ = -1;
        dataPeerDevId_.clear();
    }
    if (dataSocket >= 0) {
        socket_->Shutdown(dataSocket);
    }
    if (controlSocket >= 0) {
        socket_->Shutdown(controlSocket);
    }
    // Wait for dispatch copies taken before UnregisterCallbacks. Hold no other
    // lock here: in-flight callbacks acquire mutex_ and g_callbackMutex.
    {
        std::unique_lock<std::mutex> lock(inflight_->mutex);
        inflight_->cond.wait(lock, [this] { return inflight_->count == 0; });
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closing_ = false;
        retryStop_ = false;
        retryPending_ = false;
        retryAttempt_ = 0U;
    }
    return TRANSPORT_OK;
}

void SoftbusTransport::HandleControlBind(int32_t socket, const std::string &peerNetworkId)
{
    std::string peer = peerNetworkId;
    if (peer.empty()) {
        peer = ResolveSessionPeer(socket);
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (socket <= 0) {
            return;
        }
        // lite dsoftbus may deliver the accepted sessionId, not the listen fd.
        // Keep both so the controller can send NOTIFY_OPEN_CTRL_RESULT(5) on bind
        // instead of waiting for the first OPEN_MIC payload.
        if (controlSocket_ >= 0 && socket != controlSocket_) {
            RecordAcceptedControlSession(controlSocket_, socket);
        }
        if (peer.empty()) {
            peer = controlPeerDevId_;
        }
        controlPeerDevId_ = peer;
    }
    TransportEvent event;
    event.type = EV_CTRL_OPENED;
    event.dstDevId = peer;
    event.content = "{\"result\":0}";
    (void)std::fprintf(stderr,
        "[SoftbusTransport] control bind, socket=%d peerNetidLen=%zu\n",
        socket, peer.size());
    Emit(event);
}

void SoftbusTransport::EmitPeerResolvedCtrlOpened(const std::string &peer, int32_t socket)
{
    (void)std::fprintf(stderr,
        "[SoftbusTransport] peer resolved on control bytes, socket=%d peerNetidLen=%zu\n",
        socket, peer.size());
    TransportEvent ctrlEvent;
    ctrlEvent.type = EV_CTRL_OPENED;
    ctrlEvent.dstDevId = peer;
    ctrlEvent.content = "{\"result\":0}";
    Emit(ctrlEvent);
}

bool SoftbusTransport::MapControlToEvent(uint32_t messageType, TransportEvent &event)
{
    if (messageType == OPEN_MIC) {
        event.type = EV_OPEN_MIC;
        return true;
    }
    if (messageType == CLOSE_MIC) {
        event.type = EV_CLOSE_MIC;
        return true;
    }
    return false;
}

void SoftbusTransport::HandleControlBytes(int32_t socket, const uint8_t *data, size_t len)
{
    bool needPeer = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (socket <= 0) {
            return;
        }
        // Dispatch runs through this control listener's onBytes callback, so
        // either the listen fd or its accepted sessionId is valid here.
        if (controlSocket_ >= 0 && socket != controlSocket_) {
            RecordAcceptedControlSession(controlSocket_, socket);
        }
        needPeer = controlPeerDevId_.empty();
    }
    const std::string resolvedPeer = needPeer ? ResolveSessionPeer(socket) : std::string();

    ControlMessage message;
    if (!ParseControlMessage(data, len, message)) {
        Emit(MakeSimpleEvent(EV_ERROR, TRANSPORT_ERR_PARAM));
        return;
    }

    std::string peer;
    bool emitCtrlOpened = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (controlPeerDevId_.empty() && !resolvedPeer.empty()) {
            controlPeerDevId_ = resolvedPeer;
            emitCtrlOpened = true;
        }
        peer = controlPeerDevId_;
    }
    if (emitCtrlOpened) {
        EmitPeerResolvedCtrlOpened(peer, socket);
    }

    TransportEvent event;
    if (!MapControlToEvent(message.type, event)) {
        return;
    }
    event.msgType = message.type;
    event.content = message.content;
    // The inbound dstDevId is the local networkId carried by the sender; use the
    // solidified accepted-session peer for replies whenever it is known.
    event.dstDevId = peer.empty() ? message.dstDevId : peer;
    Emit(event);
}

void SoftbusTransport::HandleShutdown(int32_t socket, int32_t reason)
{
    bool matched = false;
    bool control = false;
    bool closing = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closing = closing_;
        if (socket == controlSocket_) {
            controlSocket_ = -1;
            control = true;
            matched = true;
        } else if (socket == dataSocket_) {
            dataSocket_ = -1;
            matched = true;
        }
    }
    if (!matched || reason == TRANSPORT_SHUTDOWN_REASON_LOCAL) {
        return;
    }
    (void)std::fprintf(stderr,
        "[SoftbusTransport] socket shutdown, control=%d reason=%d, controlReopen=%d\n",
        control ? 1 : 0, reason, (control && !closing) ? 1 : 0);
    Emit(MakeSimpleEvent(EV_PEER_CLOSED, reason));
    if (control && !closing) {
        RequestControlReopen();
    }
}

void SoftbusTransport::HandleError(int32_t socket, int32_t errorCode)
{
    bool control = false;
    bool closing = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!IsOpenSocketLocked(socket)) {
            return;
        }
        closing = closing_;
        if (socket == controlSocket_) {
            control = true;
            controlSocket_ = -1;
        }
    }
    (void)std::fprintf(stderr,
        "[SoftbusTransport] socket error, control=%d ret=%d, controlReopen=%d\n",
        control ? 1 : 0, errorCode, (control && !closing) ? 1 : 0);
    Emit(MakeSimpleEvent(EV_ERROR, errorCode));
    if (control && !closing) {
        RequestControlReopen();
    }
}

void SoftbusTransport::Emit(const TransportEvent &event)
{
    TransportEventCallback callback;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        callback = callback_;
    }
    if (callback) {
        callback(event);
    }
}

bool SoftbusTransport::IsOpenSocketLocked(int32_t socket) const
{
    return socket == controlSocket_ || socket == dataSocket_;
}
} // namespace DistributedHardware
} // namespace OHOS
