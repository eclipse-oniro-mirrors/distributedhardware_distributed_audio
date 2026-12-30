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

#ifndef OHOS_DAUDIO_MICROPHONE_GRANT_STORE_H
#define OHOS_DAUDIO_MICROPHONE_GRANT_STORE_H
#include <cstdint>
#include <string>
namespace OHOS {
namespace DistributedHardware {
// Explicit root-administered microphone consent, keyed by stable device identity.
// Remembered consent is durable; diagnostic grants remain in volatile storage.
// Neither pairing nor transport input can create either kind of grant.
class MicrophoneGrantStore final {
  public:
    explicit MicrophoneGrantStore(std::string directory = "/dev/daudio-mic-grants",
        std::string persistentDirectory = "/storage/data/daudio-mic-grants");
    bool Remember(const std::string &udid) const;
    bool Grant(const std::string &udid, uint32_t seconds, uint32_t uses) const;
    bool Revoke(const std::string &udid) const;
    bool Consume(const std::string &udid) const;

  private:
    int OpenDirectory(bool create, const std::string &path) const;
    int RememberedState(const std::string &key) const;
    bool Remove(const std::string &key, const std::string &path, bool durable) const;
    std::string directory_;
    std::string persistentDirectory_;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif
