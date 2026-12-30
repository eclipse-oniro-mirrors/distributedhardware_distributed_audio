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
// RAM-backed, root-administered, resource-specific grants. No pairing or
// transport message is allowed to create a grant. Paths are not wire input.
class MicrophoneGrantStore final {
public:
    explicit MicrophoneGrantStore(std::string directory = "/dev/daudio-mic-grants");
    bool Grant(const std::string &udid, uint32_t seconds, uint32_t uses) const;
    bool Revoke(const std::string &udid) const;
    bool Consume(const std::string &udid) const;
private:
    int OpenDirectory(bool create) const;
    std::string directory_;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif
