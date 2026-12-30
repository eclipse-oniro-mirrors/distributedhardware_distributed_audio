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

#include "microphone_grant_store.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
using OHOS::DistributedHardware::MicrophoneGrantStore;
namespace {
constexpr int COMMAND_INDEX = 1;
constexpr int DEVICE_INDEX = 2;
constexpr int SECONDS_INDEX = 3;
constexpr int USES_INDEX = 4;
constexpr int DEVICE_COMMAND_ARGUMENTS = 3;
constexpr int TEMPORARY_COMMAND_ARGUMENTS = 5;
constexpr uint32_t MAX_SECONDS = 300;
constexpr uint32_t MAX_USES = 16;
constexpr int DECIMAL_BASE = 10;
bool Number(const char *text, unsigned long max, uint32_t &out)
{
    if (text == nullptr || *text == '\0') {
        return false;
    }
    for (const char *p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
    }
    char *end = nullptr;
    unsigned long value = strtoul(text, &end, DECIMAL_BASE);
    if (*end != '\0' || value < 1 || value > max) {
        return false;
    }
    out = static_cast<uint32_t>(value);
    return true;
}
} // namespace
int main(int argc, char **argv)
{
    if (geteuid() != 0) {
        std::fprintf(stderr, "DENIED: local root administrator required\n");
        return 1;
    }
    MicrophoneGrantStore store;
    bool ok = false;
    if (argc == DEVICE_COMMAND_ARGUMENTS && std::strcmp(argv[COMMAND_INDEX], "remember") == 0) {
        ok = store.Remember(argv[DEVICE_INDEX]);
    } else if (argc == DEVICE_COMMAND_ARGUMENTS && std::strcmp(argv[COMMAND_INDEX], "revoke") == 0) {
        ok = store.Revoke(argv[DEVICE_INDEX]);
    } else if (argc == TEMPORARY_COMMAND_ARGUMENTS && std::strcmp(argv[COMMAND_INDEX], "grant") == 0) {
        uint32_t seconds = 0;
        uint32_t uses = 0;
        if (Number(argv[SECONDS_INDEX], MAX_SECONDS, seconds) && Number(argv[USES_INDEX], MAX_USES, uses)) {
            ok = store.Grant(argv[DEVICE_INDEX], seconds, uses);
        }
    } else {
        std::fprintf(stderr,
            "Usage: daudio_mic_accessctl remember <device-UDID>\n"
            "       daudio_mic_accessctl grant <device-UDID> <seconds:1-300> <starts:1-16>\n"
            "       daudio_mic_accessctl revoke <device-UDID>\n");
    }
    std::puts(ok ? "MIC_ACCESS_POLICY_UPDATED" : "MIC_ACCESS_POLICY_REJECTED");
    return ok ? 0 : 1;
}
