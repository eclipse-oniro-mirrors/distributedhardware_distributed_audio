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

#include "microphone_access_policy.h"
#include "daudio_sink_lite_common.h"
#include "microphone_grant_store.h"
#include <chrono>
#include <utility>
namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr size_t DEVICE_ID_LENGTH = 64;
constexpr size_t MAX_REQUEST_LENGTH = 128;
constexpr int32_t MAX_TIMEOUT_SECONDS = 10;
bool ValidDeviceId(const std::string &id)
{
    if (id.size() != DEVICE_ID_LENGTH) {
        return false;
    }
    for (unsigned char c : id) {
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) {
            return false;
        }
    }
    return true;
}
} // namespace
MicrophoneAccessPolicy::MicrophoneAccessPolicy(
    DeviceIdResolver resolver, RequestIdGenerator generator, std::shared_ptr<MicrophoneGrantStore> grants)
    : grants_(std::move(grants)), resolver_(std::move(resolver)), generator_(std::move(generator))
{
}

int32_t MicrophoneAccessPolicy::SetListener(sptr<IAccessListener> listener, int32_t timeout, const std::string &pkgName)
{
    if (listener == nullptr || timeout < 1 || timeout > MAX_TIMEOUT_SECONDS || pkgName.empty() ||
        pkgName.size() > MAX_REQUEST_LENGTH) {
        return DAUDIO_ERR_PARAM;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    listener_ = listener;
    timeout_ = timeout;
    pkgName_ = pkgName;
    ++generation_;
    requestId_.clear();
    decided_ = false;
    granted_ = false;
    condition_.notify_all();
    return DAUDIO_OK;
}
int32_t MicrophoneAccessPolicy::RemoveListener(const std::string &pkgName)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (pkgName.empty() || pkgName != pkgName_) {
        return DAUDIO_ERR_PARAM;
    }
    listener_ = nullptr;
    pkgName_.clear();
    ++generation_;
    requestId_.clear();
    decided_ = false;
    granted_ = false;
    condition_.notify_all();
    return DAUDIO_OK;
}
void MicrophoneAccessPolicy::Reset()
{
    std::lock_guard<std::mutex> lock(mutex_);
    listener_ = nullptr;
    pkgName_.clear();
    ++generation_;
    requestId_.clear();
    decided_ = false;
    granted_ = false;
    condition_.notify_all();
}
int32_t MicrophoneAccessPolicy::SetResult(const std::string &id, bool granted)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (id.empty() || id != requestId_ || decided_ || listener_ == nullptr) {
        return DAUDIO_ERR_PERMISSION;
    }
    decided_ = true;
    granted_ = granted;
    condition_.notify_all();
    return DAUDIO_OK;
}
bool MicrophoneAccessPolicy::IsAllowed(const std::string &peer)
{
    if (!ValidDeviceId(peer) || !resolver_ || !generator_) {
        return false;
    }
    const std::string deviceId = resolver_(peer);
    if (!ValidDeviceId(deviceId)) {
        return false;
    }
    uint64_t localGeneration = 0;
    bool localPolicy = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        localPolicy = listener_ == nullptr;
        localGeneration = generation_;
    }
    if (localPolicy) {
        const bool granted = grants_ != nullptr && grants_->Consume(deviceId);
        const bool sameDevice = granted && resolver_(peer) == deviceId;
        std::lock_guard<std::mutex> lock(mutex_);
        return sameDevice && listener_ == nullptr && generation_ == localGeneration;
    }
    return RequestAuthorization(peer, deviceId);
}

bool MicrophoneAccessPolicy::RequestAuthorization(const std::string &peer, const std::string &deviceId)
{
    const std::string id = generator_();
    if (id.empty() || id.size() > MAX_REQUEST_LENGTH) {
        return false;
    }
    sptr<IAccessListener> listener;
    std::string pkg;
    uint64_t generation = 0;
    int32_t timeout = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (listener_ == nullptr || !requestId_.empty()) {
            return false;
        }
        listener = listener_;
        pkg = pkgName_;
        timeout = timeout_;
        generation = generation_;
        requestId_ = id;
        decided_ = false;
        granted_ = false;
    }
    bool notified = false;
    try {
        AuthDeviceInfo info{peer, "", 0};
        listener->OnRequestHardwareAccess(id, info, DHType::AUDIO, pkg);
        notified = true;
    } catch (...) {
        // An unavailable or throwing authorization endpoint never grants access.
    }
    bool allowed = false;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        if (notified) {
            condition_.wait_for(lock, std::chrono::seconds(timeout), [this, generation]() {
                return decided_ || generation_ != generation;
            });
        }
        allowed = generation_ == generation && requestId_ == id && decided_ && granted_;
        if (requestId_ == id) {
            requestId_.clear();
            decided_ = false;
            granted_ = false;
        }
    }
    // A result cannot authorize a different device after an identity remap.
    return allowed && resolver_(peer) == deviceId;
}
} // namespace DistributedHardware
} // namespace OHOS
