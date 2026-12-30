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

#include "daudio_sink_lite.h"

#include "capture_adapter.h"
#include "device_manager.h"
#include "dh_utils_tool.h"
#include "distributed_hardware_log.h"
#include "softbus_transport.h"
#include <cstring>

#undef DH_LOG_TAG
#define DH_LOG_TAG "AudioSinkLite"

namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr int32_t MAX_TRUSTED_DEVICES = 100;
std::string ResolveTrustedMicrophonePeer(const std::string &peer)
{
    DeviceManager *manager = DmDeviceManagerGetInstance();
    if (manager == nullptr || manager->vtable == nullptr || manager->vtable->GetTrustedDeviceList == nullptr) {
        return {};
    }
    DmString package = DmStringCreate("ohos.dhardware");
    DmString extra = DmStringCreateEmpty();
    DmVec_DmDeviceInfo devices;
    (void)DmVec_DmDeviceInfo_Init(&devices);
    int32_t result = manager->vtable->GetTrustedDeviceList(&package, &extra, &devices);
    DmStringDestroy(&package);
    DmStringDestroy(&extra);
    bool trusted = false;
    int32_t count = DmVec_DmDeviceInfo_Size(&devices);
    if (result == 0 && count > 0 && count <= MAX_TRUSTED_DEVICES) {
        for (int32_t index = 0; index < count; ++index) {
            const DmDeviceInfo *info = DmVec_DmDeviceInfo_At(&devices, index);
            if (info != nullptr &&
                peer == std::string(info->networkId, strnlen(info->networkId, DM_MAX_DEVICE_ID_LEN))) {
                trusted = true;
                break;
            }
        }
    }
    DmVec_DmDeviceInfo_Destroy(&devices);
    return trusted ? GetUDIDByDm(peer) : std::string();
}
} // namespace
AudioSinkLite::AudioSinkLite()
    : accessPolicy_(std::make_shared<MicrophoneAccessPolicy>(
          [](const std::string &peer) {
              return ResolveTrustedMicrophonePeer(peer);
          },
          []() {
              return GetRandomID();
          }))
{
}

int32_t AudioSinkLite::SetAccessListener(sptr<IAccessListener> listener, int32_t &timeOut, const std::string &pkgName)
{
    return accessPolicy_->SetListener(listener, timeOut, pkgName);
}
int32_t AudioSinkLite::RemoveAccessListener(const std::string &pkgName)
{
    return accessPolicy_->RemoveListener(pkgName);
}
int32_t AudioSinkLite::SetAuthorizationResult(const std::string &requestId, bool granted)
{
    return accessPolicy_->SetResult(requestId, granted);
}

int32_t AudioSinkLite::InitSink(const std::string &params)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_) {
        DHLOGI("InitSink audio lite is idempotent, already initialized.");
        return DAUDIO_OK;
    }
    auto controller = std::make_shared<AudioSinkController>(std::make_shared<AudioLiteCaptureSource>());
    (void)controller->SetCaptureFactory([]() {
        return std::make_shared<AudioLiteCaptureSource>();
    });
    auto policy = accessPolicy_;
    (void)controller->SetMicrophoneAccessCheck([policy](const std::string &peer) {
        return policy->IsAllowed(peer);
    });
    std::weak_ptr<AudioSinkController> weakController = controller;
    auto transport = std::make_shared<SoftbusTransport>(
        [weakController](const TransportEvent &event) {
            auto owner = weakController.lock();
            if (owner != nullptr) {
                owner->OnTransportEvent(event);
            }
        },
        nullptr,
        []() {
            return GetLocalNetworkId();
        });
    const std::string localNetId = GetLocalNetworkId();
    transport->SetExpectedNetworkId(localNetId);
    if (controller->SetTransport(transport) != DAUDIO_OK) {
        DHLOGE("InitSink audio lite set transport failed.");
        return DAUDIO_ERR_PARAM;
    }
    if (controller->OpenControl() != DAUDIO_OK) {
        DHLOGE(
            "InitSink audio lite open control channel failed, sessionName:%{public}s.", TRANSPORT_CONTROL_SESSION_NAME);
        return DAUDIO_ERR_CHANNEL;
    }
    controller_ = controller;
    initialized_ = true;
    DHLOGI("InitSink audio lite control session ready, sessionName:%{public}s, netidLength:%{public}zu.",
        TRANSPORT_CONTROL_SESSION_NAME, localNetId.size());
    DHLOGI("InitSink audio lite success, params length:%{public}zu.", params.size());
    return DAUDIO_OK;
}

int32_t AudioSinkLite::ReleaseSink()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ && controller_ == nullptr) {
        DHLOGI("ReleaseSink audio lite is idempotent.");
        return DAUDIO_OK;
    }
    accessPolicy_->Reset();
    if (controller_ != nullptr) {
        int32_t ret = controller_->Close();
        if (ret != DAUDIO_OK) {
            DHLOGE("ReleaseSink close sink failed, ret:%{public}d.", ret);
        }
        controller_.reset();
    }
    initialized_ = false;
    DHLOGI("ReleaseSink audio lite success.");
    return DAUDIO_OK;
}

int32_t AudioSinkLite::SubscribeLocalHardware(const std::string &dhId, const std::string &params)
{
    DHLOGI("SubscribeLocalHardware is not used by SR-5, dhId length:%{public}zu, params length:%{public}zu.",
        dhId.size(), params.size());
    return DAUDIO_OK;
}

int32_t AudioSinkLite::UnsubscribeLocalHardware(const std::string &dhId)
{
    DHLOGI("UnsubscribeLocalHardware is not used by SR-5, dhId length:%{public}zu.", dhId.size());
    return DAUDIO_OK;
}

int32_t AudioSinkLite::RegisterPrivacyResources(std::shared_ptr<PrivacyResourcesListener> listener)
{
    DHLOGI("RegisterPrivacyResources is a safe no-op in lite, listener null:%{public}d.", listener == nullptr);
    return DAUDIO_OK;
}

int32_t AudioSinkLite::PauseDistributedHardware(const std::string &networkId)
{
    DHLOGI("PauseDistributedHardware is a safe no-op in SR-5, networkId length:%{public}zu.", networkId.size());
    return DAUDIO_OK;
}

int32_t AudioSinkLite::ResumeDistributedHardware(const std::string &networkId)
{
    DHLOGI("ResumeDistributedHardware is a safe no-op in SR-5, networkId length:%{public}zu.", networkId.size());
    return DAUDIO_OK;
}

int32_t AudioSinkLite::StopDistributedHardware(const std::string &networkId)
{
    DHLOGI("StopDistributedHardware stops capture, networkId length:%{public}zu.", networkId.size());
    return StopSink();
}

int32_t AudioSinkLite::StartSink()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || controller_ == nullptr) {
        DHLOGE("StartSink failed, audio sink is not initialized.");
        return DAUDIO_ERR_NOT_OPEN;
    }
    int32_t ret = controller_->Start();
    if (ret != DAUDIO_OK) {
        DHLOGE("StartSink failed, ret:%{public}d.", ret);
        return ret;
    }
    return DAUDIO_OK;
}

int32_t AudioSinkLite::StopSink()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || controller_ == nullptr) {
        DHLOGE("StopSink failed, audio sink is not initialized.");
        return DAUDIO_ERR_NOT_OPEN;
    }
    int32_t ret = controller_->Stop();
    if (ret == DAUDIO_ERR_NOT_OPEN) {
        DHLOGI("StopSink is idempotent, capture is not running.");
        return DAUDIO_OK;
    }
    if (ret != DAUDIO_OK) {
        DHLOGE("StopSink failed, ret:%{public}d.", ret);
    }
    return ret;
}

IDistributedHardwareSink *GetAudioSinkHardwareHandler()
{
    static AudioSinkLite instance;
    DHLOGI("GetAudioSinkHardwareHandler lite.");
    return &instance;
}
} // namespace DistributedHardware
} // namespace OHOS