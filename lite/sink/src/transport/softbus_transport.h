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

#ifndef OHOS_DAUDIO_SOFTBUS_TRANSPORT_H
#define OHOS_DAUDIO_SOFTBUS_TRANSPORT_H

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "transport_events.h"

namespace OHOS {
namespace DistributedHardware {
struct SocketParams {
    std::string name;
    std::string peerName;
    std::string peerNetworkId;
    std::string pkgName;
    int32_t dataType = 0;
};

// Dispatch copies counted under g_callbackMutex; Close() waits for zero.
struct CallbackInflight {
    std::mutex mutex;
    std::condition_variable cond;
    int32_t count = 0;
};

struct SocketCallbacks {
    std::function<void(int32_t socket, const std::string &peerNetworkId, int32_t dataType)> onBind;
    std::function<void(int32_t socket, int32_t reason)> onShutdown;
    std::function<void(int32_t socket, const uint8_t *data, size_t len)> onBytes;
    std::function<void(int32_t socket, int32_t errorCode)> onError;
    std::shared_ptr<CallbackInflight> inflight;
};

class ITransportSocket {
public:
    virtual ~ITransportSocket() = default;

    virtual int32_t Create(const SocketParams &params) = 0;
    virtual int32_t Listen(int32_t socket, const SocketCallbacks &callbacks) = 0;
    virtual int32_t Bind(int32_t socket, const SocketCallbacks &callbacks) = 0;
    virtual int32_t SendBytes(int32_t socket, const void *data, uint32_t len) = 0;
    virtual int32_t SendStream(int32_t socket, const uint8_t *payload, size_t len,
        const std::string &ext) = 0;
    virtual void Shutdown(int32_t socket) = 0;
};

using TransportEventCallback = std::function<void(const TransportEvent &event)>;
using NetworkIdProvider = std::function<std::string()>;

struct ControlRetryPolicy {
    std::vector<int32_t> backoffMs { 1000, 2000, 5000, 10000 };
    uint32_t maxAttempts = 5U;
    // T-SR5-89/92: while no peer is bound, refresh the control session-server
    // registration with a non-destructive Create()/re-Listen at this interval.
    // lite dsoftbus can silently lose the server entry after a softbus recovery.
    int32_t reassertIntervalMs = 5000;
};

class ITransport {
public:
    virtual ~ITransport() = default;

    virtual int32_t OpenControl() = 0;
    virtual int32_t OpenData(const std::string &peerDevId) = 0;
    virtual int32_t SendBytes(uint32_t type, const std::string &content, const std::string &dstDevId) = 0;
    virtual int32_t SendFrame(const uint8_t *payload, size_t len, const std::string &ext,
        int64_t ptsUs, uint32_t seq) = 0;
    // Closes only the data channel so the control server stays alive across
    // OPEN_MIC/CLOSE_MIC cycles (SR-6 lifecycle requirement).
    virtual int32_t CloseData() = 0;
    virtual int32_t Close() = 0;
    virtual uint64_t GetControlSessionId(const std::string &peer) const { (void)peer; return 0; }
};

class SoftbusTransport : public ITransport {
public:
    explicit SoftbusTransport(TransportEventCallback callback,
        std::shared_ptr<ITransportSocket> socket = nullptr,
        NetworkIdProvider netIdProvider = nullptr,
        const ControlRetryPolicy &retryPolicy = ControlRetryPolicy());
    ~SoftbusTransport() override;
    SoftbusTransport(const SoftbusTransport &) = delete;
    SoftbusTransport &operator=(const SoftbusTransport &) = delete;

    int32_t OpenControl() override;
    int32_t OpenData(const std::string &peerDevId) override;
    int32_t SendBytes(uint32_t type, const std::string &content, const std::string &dstDevId) override;
    int32_t SendFrame(const uint8_t *payload, size_t len, const std::string &ext,
        int64_t ptsUs, uint32_t seq) override;
    int32_t CloseData() override;
    int32_t Close() override;
    uint64_t GetControlSessionId(const std::string &peer) const override;

    void SetExpectedNetworkId(const std::string &networkId);
    bool IsControlOpen() const;
    // T-SR5-73/89: refresh the control server before a new L2 enable/bind.
    int32_t RefreshControl();
    // Non-destructive re-assert: re-run Create()/Listen() without removing a live
    // registration first; never shuts down an accepted peer session.
    int32_t ReassertControlServer();

private:
    SocketCallbacks MakeControlCallbacks();
    void ReassertLoop();
    void HandleControlBytes(int32_t socket, const uint8_t *data, size_t len);
    void HandleControlBind(int32_t socket, const std::string &peerNetworkId);
    void HandleShutdown(int32_t socket, int32_t reason);
    void HandleError(int32_t socket, int32_t errorCode);
    void Emit(const TransportEvent &event);
    bool IsOpenSocketLocked(int32_t socket) const;
    int32_t OpenControlAttempt(uint32_t attempt);
    void RequestControlReopen();
    void ControlRetryLoop();
    void StopControlRetry();
    std::string ResolveNetworkId() const;
    void ClearOpeningControl();
    bool IsExpectedNetid(const std::string &netid, const std::string &expectedNetId);
    int32_t CreateControlListenSocket(const std::string &controlName, const std::string &netid,
        uint32_t attempt);
    int32_t CreateReassertSocket(const std::string &controlName);
    void AdoptReassertedSocket(int32_t oldSocket, int32_t socket, bool &shutdownNew,
        int32_t &shutdownOld);
    bool RunOneRetryCycle();
    void HandleRetryResult(int32_t ret);
    int32_t CreateDataSocket(const std::string &dataName, const std::string &dataPeerName,
        const std::string &peerDevId);
    SocketCallbacks MakeDataCallbacks();
    void EmitPeerResolvedCtrlOpened(const std::string &peer, int32_t socket);
    bool MapControlToEvent(uint32_t messageType, TransportEvent &event);

    TransportEventCallback callback_;
    std::shared_ptr<ITransportSocket> socket_;
    mutable std::mutex mutex_;
    int32_t controlSocket_ = -1;
    int32_t acceptedControlSocket_ = -1;
    uint64_t controlSessionId_ = 0;
    uint64_t nextControlSessionId_ = 0;
    int32_t dataSocket_ = -1;
    // Stable owner for SocketInfo.name; lite dsoftbus may keep the pointer for
    // the lifetime of the session server registration.
    std::string controlName_ = TRANSPORT_CONTROL_SESSION_NAME;
    std::string dataName_ = TRANSPORT_DATA_SESSION_NAME;
    std::string dataPeerName_ = TRANSPORT_DATA_PEER_SESSION_NAME;
    std::string controlPeerDevId_;
    std::string dataPeerDevId_;
    bool openingControl_ = false;
    bool openingData_ = false;
    bool closing_ = false;
    std::string expectedNetworkId_;
    NetworkIdProvider netIdProvider_;
    ControlRetryPolicy retryPolicy_;
    std::thread retryThread_;
    std::condition_variable retryCond_;
    bool retryStop_ = false;
    bool retryPending_ = false;
    uint32_t retryAttempt_ = 0U;
    std::thread reassertThread_;
    std::condition_variable reassertCond_;
    bool reassertStop_ = false;
    std::shared_ptr<CallbackInflight> inflight_ = std::make_shared<CallbackInflight>();
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_DAUDIO_SOFTBUS_TRANSPORT_H
