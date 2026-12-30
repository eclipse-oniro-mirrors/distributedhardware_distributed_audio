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

#ifndef OHOS_DAUDIO_MICROPHONE_ACCESS_POLICY_H
#define OHOS_DAUDIO_MICROPHONE_ACCESS_POLICY_H
#include "iaccess_listener.h"
#include "microphone_grant_store.h"
#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
namespace OHOS {
namespace DistributedHardware {
using MicrophoneAccessCheck = std::function<bool(const std::string &)>;
// Only the trusted, in-process framework registers the listener and supplies
// decisions. Neither OPEN_MIC contents nor pairing state can grant access.
class MicrophoneAccessPolicy final {
  public:
    using DeviceIdResolver = std::function<std::string(const std::string &)>;
    using RequestIdGenerator = std::function<std::string()>;
    MicrophoneAccessPolicy(DeviceIdResolver resolver, RequestIdGenerator generator,
        std::shared_ptr<MicrophoneGrantStore> grants = std::make_shared<MicrophoneGrantStore>());
    MicrophoneAccessPolicy(const MicrophoneAccessPolicy &) = delete;
    MicrophoneAccessPolicy &operator=(const MicrophoneAccessPolicy &) = delete;
    int32_t SetListener(sptr<IAccessListener> listener, int32_t timeout, const std::string &pkgName);
    int32_t RemoveListener(const std::string &pkgName);
    int32_t SetResult(const std::string &requestId, bool granted);
    bool IsAllowed(const std::string &peerNetworkId);
    void Reset();

  private:
    bool RequestAuthorization(const std::string &peer, const std::string &deviceId);
    std::shared_ptr<MicrophoneGrantStore> grants_;
    DeviceIdResolver resolver_;
    RequestIdGenerator generator_;
    std::mutex mutex_;
    std::condition_variable condition_;
    sptr<IAccessListener> listener_;
    std::string pkgName_;
    std::string requestId_;
    int32_t timeout_ = 0;
    uint64_t generation_ = 0;
    bool decided_ = false;
    bool granted_ = false;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif
