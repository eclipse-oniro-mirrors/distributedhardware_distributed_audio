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
#include <cstring>
#include <cstdlib>
#include <unistd.h>
using OHOS::DistributedHardware::MicrophoneGrantStore;
namespace {
bool Number(const char *text, unsigned long max, uint32_t &out)
{
    if (text == nullptr || *text == '\0') { return false; }
    for (const char *p = text; *p != '\0'; ++p) { if (*p < '0' || *p > '9') { return false; } }
    char *end = nullptr;
    unsigned long value = strtoul(text, &end, 10);
    if (*end != '\0' || value < 1 || value > max) { return false; }
    out = static_cast<uint32_t>(value); return true;
}
}
int main(int argc, char **argv)
{
    if (geteuid() != 0) { std::fprintf(stderr, "DENIED: local root administrator required\n"); return 1; }
    MicrophoneGrantStore store;
    bool ok = false;
    if (argc == 3 && std::strcmp(argv[1], "revoke") == 0) {
        ok = store.Revoke(argv[2]);
    } else if (argc == 5 && std::strcmp(argv[1], "grant") == 0) {
        uint32_t seconds = 0, uses = 0;
        if (Number(argv[3], 300, seconds) && Number(argv[4], 16, uses)) {
            ok = store.Grant(argv[2], seconds, uses);
        }
    } else {
        std::fprintf(stderr, "Usage: daudio_mic_accessctl grant <device-UDID> <seconds:1-300> <starts:1-16>\n"
            "       daudio_mic_accessctl revoke <device-UDID>\n");
    }
    std::puts(ok ? "MIC_ACCESS_POLICY_UPDATED" : "MIC_ACCESS_POLICY_REJECTED");
    return ok ? 0 : 1;
}
