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

// Linux host regression: production policy, controller, transport and parser;
// only hardware capture and the underlying SoftBus C functions are substituted.
#include "audio_sink_controller.h"
#include "microphone_access_policy.h"
#include "socket.h"
#include "softbus_transport.h"
#include "wire_encoder.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>
namespace {
constexpr int OBSERVATION_TIMEOUT_SECONDS = 3;
constexpr size_t MAX_EVENT_BYTES = 128U * 1024U;
constexpr int SECURE_FILE_MODE = 0600;
constexpr int INSECURE_FILE_MODE = 0644;
constexpr int CAPTURE_FRAME_BYTES = 3840;
constexpr int UNPRIVILEGED_UID = 65534;
constexpr int QUEUE_STRESS_COUNT = 10000;
constexpr int QUEUE_STRESS_BYTES = 2048;
constexpr int EXPIRY_WAIT_MS = 1100;
constexpr int INVALID_GRANT_SECONDS = 301;
constexpr int INVALID_GRANT_USES = 17;
constexpr int FOREIGN_SOCKET = 200;
constexpr int OWNER_SOCKET = 100;
constexpr int DEVICE_ID_LENGTH = 64;
constexpr int TEMP_GRANT_SECONDS = 60;
constexpr int CONCURRENT_CONSUMERS = 16;
constexpr int DATA_EVENT_LIMIT = 24;
constexpr int FOREIGN_CLOSE_SETTLE_MS = 20;
constexpr int FIRST_SOCKET = 10;
constexpr int START_STOP_ROUNDS = 3;
constexpr int POLL_INTERVAL_MS = 2;
} // namespace
namespace {
void Require(bool value, const char *message);
}
namespace OHOS {
namespace DistributedHardware {
class AudioSinkSecurityTest {
  public:
    static void CheckQueue(const std::shared_ptr<AudioSinkController> &controller)
    {
        std::lock_guard<std::mutex> lock(controller->mutex_);
        controller->events_.clear();
        for (int n = 0; n < QUEUE_STRESS_COUNT; ++n) {
            AudioSinkController::PendingEvent event;
            event.kind = AudioSinkController::Event::OPEN;
            event.dstDevId = std::to_string(n);
            event.content = std::string(QUEUE_STRESS_BYTES, 'x');
            controller->EnqueueEventLocked(event);
        }
        Require(controller->events_.size() <= DATA_EVENT_LIMIT, "event count unbounded");
        size_t bytes = 0;
        for (const auto &e : controller->events_) {
            bytes += e.content.size() + e.dstDevId.size();
        }
        Require(bytes <= MAX_EVENT_BYTES, "event bytes unbounded");
        AudioSinkController::PendingEvent stop;
        stop.kind = AudioSinkController::Event::CLOSE;
        stop.content = std::string(MAX_EVENT_BYTES + 1, 'x');
        controller->EnqueueEventLocked(stop);
        Require(controller->emergencyStop_, "saturated queue lost stop fallback");
        controller->events_.clear();
        controller->emergencyStop_ = false;
    }
};
} // namespace DistributedHardware
} // namespace OHOS
using namespace OHOS;
using namespace OHOS::DistributedHardware;
namespace {
ISocketListener g_listener{};
std::atomic<int> g_nextSocket{FIRST_SOCKET};
std::atomic<int> g_frames{0};
const std::string PEER(DEVICE_ID_LENGTH, 'a');
const std::string OTHER(DEVICE_ID_LENGTH, 'b');
void Require(bool value, const char *message)
{
    if (!value) {
        throw std::runtime_error(message);
    }
}
template <class F> void Until(F predicate)
{
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(OBSERVATION_TIMEOUT_SECONDS);
    while (!predicate()) {
        Require(std::chrono::steady_clock::now() < end, "observation timed out");
        std::this_thread::sleep_for(std::chrono::milliseconds(POLL_INTERVAL_MS));
    }
}
struct Counts {
    std::atomic<int> opens{0}, starts{0}, stops{0}, closes{0};
};
class Capture : public ICaptureSource {
  public:
    explicit Capture(std::shared_ptr<Counts> counts) : counts_(std::move(counts))
    {
    }
    int32_t Open(const CaptureFormat &) override
    {
        ++counts_->opens;
        return DAUDIO_OK;
    }
    int32_t Start() override
    {
        ++counts_->starts;
        return DAUDIO_OK;
    }
    int32_t Stop() override
    {
        ++counts_->stops;
        return DAUDIO_OK;
    }
    int32_t Close() override
    {
        ++counts_->closes;
        return DAUDIO_OK;
    }
    int32_t ReadFrame(uint8_t *buffer, size_t len, size_t &read) override
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(POLL_INTERVAL_MS));
        read = std::min(len, size_t(CAPTURE_FRAME_BYTES));
        std::fill(buffer, buffer + read, 1);
        return DAUDIO_OK;
    }

  private:
    std::shared_ptr<Counts> counts_;
};
class Decision : public IAccessListener {
  public:
    std::function<void(const std::string &)> handler;
    std::atomic<int> requests{0};
    void OnRequestHardwareAccess(
        const std::string &id, AuthDeviceInfo info, const DHType type, const std::string &) override
    {
        Require(info.networkId == PEER && type == DHType::AUDIO, "wrong authorization resource/peer");
        ++requests;
        handler(id);
    }
};
std::shared_ptr<MicrophoneAccessPolicy> Policy()
{
    auto seq = std::make_shared<std::atomic<int>>(0);
    return std::make_shared<MicrophoneAccessPolicy>(
        [](const std::string &peer) {
            return peer == PEER ? std::string(DEVICE_ID_LENGTH, 'c') : std::string();
        },
        [seq] {
            return "host-request-" + std::to_string(++*seq);
        });
}
void SendControl(int socket, uint32_t type)
{
    std::string message;
    Require(WireEncoder().EncodeControl(type, "{}", PEER, message) == 0, "encode failed");
    g_listener.OnBytes(socket, message.data(), static_cast<uint32_t>(message.size()));
}
void BindPeer(int socket, const std::string &peer)
{
    PeerSocketInfo info{};
    info.networkId = const_cast<char *>(peer.c_str());
    info.dataType = HOST_BYTES;
    g_listener.OnBind(socket, info);
}
} // namespace
extern "C" {
int32_t Socket(SocketInfo)
{
    return g_nextSocket++;
}
int32_t Listen(int32_t, const QosTV *, uint32_t, const ISocketListener *cb)
{
    g_listener = *cb;
    return 0;
}
int32_t Bind(int32_t, const QosTV *, uint32_t, const ISocketListener *)
{
    return 0;
}
void Shutdown(int32_t)
{
}
int32_t SendBytes(int32_t, const void *, uint32_t)
{
    return 0;
}
int32_t SendStream(int32_t, const StreamData *, const StreamData *, const StreamFrameInfo *)
{
    ++g_frames;
    return 0;
}
}
void TestFileGuards(
    const std::shared_ptr<MicrophoneGrantStore> &grants, const std::string &directory, const std::string &udid)
{
    Require(grants->Grant(udid, TEMP_GRANT_SECONDS, 1), "grant before file mode check");
    Require(chmod((directory + "/" + udid).c_str(), INSECURE_FILE_MODE) == 0, "change grant mode");
    Require(!grants->Consume(udid), "insecure grant permissions accepted");
    Require(chmod((directory + "/" + udid).c_str(), SECURE_FILE_MODE) == 0, "restore grant mode");
    Require(grants->Consume(udid), "valid grant rejected");
    Require(grants->Grant(udid, 1, 1), "expiring grant");
    std::this_thread::sleep_for(std::chrono::milliseconds(EXPIRY_WAIT_MS));
    Require(!grants->Consume(udid), "expired grant accepted");
    Require(grants->Revoke(udid), "revoke expired grant");
    Require(symlink(".lock", (directory + "/" + udid).c_str()) == 0, "symlink fixture");
    Require(!grants->Consume(udid), "symlink grant accepted");
    Require(grants->Revoke(udid), "remove symlink fixture");
}
void TestConcurrentAndUnprivileged(const std::shared_ptr<MicrophoneGrantStore> &grants, const std::string &udid)
{
    Require(grants->Grant(udid, TEMP_GRANT_SECONDS, 1), "single-use concurrent grant");
    std::atomic<int> accepted{0};
    std::vector<std::thread> consumers;
    for (int n = 0; n < CONCURRENT_CONSUMERS; ++n) {
        consumers.emplace_back([&] {
            if (grants->Consume(udid)) {
                ++accepted;
            }
        });
    }
    for (auto &consumer : consumers) {
        consumer.join();
    }
    Require(accepted == 1, "single-use grant consumed more than once");
    pid_t child = fork();
    Require(child >= 0, "non-root test fork");
    if (child == 0) {
        if (setgid(UNPRIVILEGED_UID) != 0 || setuid(UNPRIVILEGED_UID) != 0) {
            _exit(POLL_INTERVAL_MS);
        }
        _exit(!grants->Grant(udid, TEMP_GRANT_SECONDS, 1) && !grants->Consume(udid) ? 0 : 1);
    }
    int childStatus = 0;
    Require(waitpid(child, &childStatus, 0) == child, "wait for non-root test");
    Require(WIFEXITED(childStatus) && WEXITSTATUS(childStatus) == 0, "non-root authorization accepted");
}
void TestLocalController(const std::shared_ptr<MicrophoneGrantStore> &grants,
    const std::shared_ptr<MicrophoneAccessPolicy> &localPolicy, const std::string &udid)
{
    auto localCounts = std::make_shared<Counts>();
    {
        AudioSinkController local(std::make_shared<Capture>(localCounts));
        local.SetCaptureFactory([localCounts] {
            return std::make_shared<Capture>(localCounts);
        });
        local.SetMicrophoneAccessCheck([localPolicy](const std::string &peer) {
            return localPolicy->IsAllowed(peer);
        });
        Require(local.Start(PEER) == DAUDIO_ERR_PERMISSION && localCounts->opens == 0, "ungranted hardware access");
        Require(grants->Grant(udid, TEMP_GRANT_SECONDS, START_STOP_ROUNDS), "three-use administrator grant");
        for (int round = 0; round < START_STOP_ROUNDS; ++round) {
            Require(local.Start(PEER) == 0 && local.Stop() == 0, "administrator-authorized start/stop");
        }
        Require(local.Start(PEER) == DAUDIO_ERR_PERMISSION && localCounts->opens == START_STOP_ROUNDS,
            "grant exhausted at controller");
    }
}
void TestLocalAdministrator()
{
    Require(geteuid() == 0, "administrator policy tests require root in an isolated host test environment");
    char name[] = "/tmp/daudio-mic-policy-XXXXXX";
    Require(mkdtemp(name) != nullptr, "temporary policy root");
    const std::string parent = name;
    const std::string directory = parent + "/grants";
    auto grants = std::make_shared<MicrophoneGrantStore>(directory, parent + "/remembered");
    const std::string udid(DEVICE_ID_LENGTH, 'c');
    Require(!grants->Consume(udid), "missing grant allowed capture");
    Require(!grants->Grant("../invalid", TEMP_GRANT_SECONDS, 1), "invalid device grant accepted");
    Require(
        !grants->Grant(udid, INVALID_GRANT_SECONDS, 1) && !grants->Grant(udid, TEMP_GRANT_SECONDS, INVALID_GRANT_USES),
        "unbounded grant accepted");
    Require(grants->Grant(udid, TEMP_GRANT_SECONDS, START_STOP_ROUNDS), "administrator grant failed");
    auto localPolicy = std::make_shared<MicrophoneAccessPolicy>(
        [](const std::string &peer) {
            return peer == PEER ? std::string(DEVICE_ID_LENGTH, 'c') : std::string();
        },
        [] {
            return "unused-for-local-policy";
        },
        grants);
    Require(!localPolicy->IsAllowed(OTHER), "unresolved identity consumed grant");
    Require(localPolicy->IsAllowed(PEER) && localPolicy->IsAllowed(PEER) && localPolicy->IsAllowed(PEER),
        "local administrator policy did not authorize the correct device");
    Require(!localPolicy->IsAllowed(PEER), "exhausted grant reused");
    TestFileGuards(grants, directory, udid);
    TestConcurrentAndUnprivileged(grants, udid);
    // Exercise the real administrator backend through the production
    // controller, with no g_listener and no automatically granting callback.
    TestLocalController(grants, localPolicy, udid);
    unlink((directory + "/.lock").c_str());
    rmdir(directory.c_str());
    rmdir(parent.c_str());
    std::cout << "PASS: real local-admin grant/consume/revoke/expiry/mode/symlink/concurrency/non-root and three "
                 "authorized controller cycles\n";
}
void TestLateResult(const std::shared_ptr<AudioSinkController> &controller,
    const std::shared_ptr<MicrophoneAccessPolicy> &policy, const std::shared_ptr<Decision> &decision,
    const std::shared_ptr<Counts> &counts)
{
    std::string late;
    std::mutex lateMutex;
    decision->handler = [&](const std::string &id) {
        std::lock_guard<std::mutex> lock(lateMutex);
        late = id;
    };
    SendControl(OWNER_SOCKET, OPEN_MIC);
    Until([&] {
        std::lock_guard<std::mutex> lock(lateMutex);
        return !late.empty();
    });
    g_listener.OnShutdown(OWNER_SOCKET, HOST_REMOTE_CLOSE);
    {
        std::lock_guard<std::mutex> lock(lateMutex);
        policy->SetResult(late, true);
    }
    Until([&] {
        return controller->GetState() == AudioSinkState::IDLE;
    });
    Require(counts->opens == START_STOP_ROUNDS, "late grant on disconnected session started hardware");
}
void TestCallbackDenials(
    const std::shared_ptr<MicrophoneAccessPolicy> &policy, const std::shared_ptr<Decision> &decision)
{
    decision->handler = [policy](const std::string &id) {
        Require(policy->SetResult("forged", true) == DAUDIO_ERR_PERMISSION, "forged grant accepted");
        Require(policy->SetResult(id, false) == 0, "deny decision rejected");
        Require(policy->SetResult(id, true) == DAUDIO_ERR_PERMISSION, "duplicate decision changed outcome");
    };
    Require(!policy->IsAllowed(PEER), "explicit deny allowed access");
    decision->handler = [](const std::string &) {
    };
    Require(!policy->IsAllowed(PEER), "authorization timeout allowed access");
}
struct TransportContext {
    std::shared_ptr<AudioSinkController> controller;
    std::shared_ptr<SoftbusTransport> transport;
};
TransportContext CreateTransportController(const std::shared_ptr<MicrophoneAccessPolicy> &policy,
    const std::shared_ptr<Counts> &counts, const std::shared_ptr<Decision> &decision)
{
    auto controller = std::make_shared<AudioSinkController>(std::make_shared<Capture>(counts));
    controller->SetCaptureFactory([counts] {
        return std::make_shared<Capture>(counts);
    });
    controller->SetMicrophoneAccessCheck([policy](const std::string &peer) {
        return policy->IsAllowed(peer);
    });
    policy->Reset();
    Require(controller->Start(PEER) == DAUDIO_ERR_PERMISSION && counts->opens == 0 && counts->starts == 0,
        "unauthorized request reached hardware");
    policy->SetListener(sptr<IAccessListener>(decision.get()), 1, "host.authorizer");
    decision->handler = [policy](const std::string &id) {
        Require(policy->SetResult(id, true) == 0, "grant rejected");
    };
    std::weak_ptr<AudioSinkController> weak = controller;
    auto transport = std::make_shared<SoftbusTransport>(
        [weak](const TransportEvent &event) {
            auto current = weak.lock();
            if (current) {
                current->OnTransportEvent(event);
            }
        },
        nullptr,
        [] {
            return std::string(DEVICE_ID_LENGTH, 'd');
        });
    Require(controller->SetTransport(transport) == 0 && controller->OpenControl() == 0, "control open failed");
    return {controller, transport};
}
void TestControlRounds(const TransportContext &context, const std::shared_ptr<Counts> &counts)
{
    BindPeer(OWNER_SOCKET, PEER);
    const auto owner = context.transport->GetControlSessionId(PEER);
    Require(owner != 0, "missing real owner");
    BindPeer(FOREIGN_SOCKET, OTHER);
    Require(context.transport->GetControlSessionId(OTHER) == 0 && context.transport->GetControlSessionId(PEER) == owner,
        "second peer replaced owner");
    for (int round = 0; round < START_STOP_ROUNDS; ++round) {
        SendControl(OWNER_SOCKET, OPEN_MIC);
        Until([&] {
            return context.controller->GetState() == AudioSinkState::RUNNING;
        });
        Until([] {
            return g_frames.load() > 0;
        });
        SendControl(FOREIGN_SOCKET, CLOSE_MIC);
        std::this_thread::sleep_for(std::chrono::milliseconds(FOREIGN_CLOSE_SETTLE_MS));
        Require(context.controller->GetState() == AudioSinkState::RUNNING, "foreign close stopped capture");
        SendControl(OWNER_SOCKET, CLOSE_MIC);
        Until([&] {
            return context.controller->GetState() == AudioSinkState::IDLE;
        });
    }
    Require(counts->starts == START_STOP_ROUNDS && counts->stops == START_STOP_ROUNDS &&
            counts->closes == START_STOP_ROUNDS,
        "three start/stop cycles incomplete");
}
void TestCallbackAndTransport()
{
    auto policy = Policy();
    Require(!policy->IsAllowed(PEER), "missing listener allowed access");
    Require(!policy->IsAllowed(OTHER), "unknown identity allowed access");
    auto decision = std::make_shared<Decision>();
    Require(
        policy->SetListener(sptr<IAccessListener>(decision.get()), 1, "host.authorizer") == 0, "listener registration");
    TestCallbackDenials(policy, decision);
    auto counts = std::make_shared<Counts>();
    auto context = CreateTransportController(policy, counts, decision);
    auto controller = context.controller;
    TestControlRounds(context, counts);
    TestLateResult(controller, policy, decision, counts);
    AudioSinkSecurityTest::CheckQueue(controller);
    controller->Close();
    controller.reset();
    std::cout << "PASS: deny/identity/forgery/duplicate/timeout; authorized three cycles; foreign session; stale "
                 "grant; bounded queue and stop fallback\n";
}
int main()
{
    try {
        TestLocalAdministrator();
        TestCallbackAndTransport();
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
