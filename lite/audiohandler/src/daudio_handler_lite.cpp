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

/*
 * L1 lite audio hardware handler (SR-5 TASK-4).
 * Implements the fwk-frozen IHardwareHandler face and reports exactly one
 * microphone capability item (contracts/sr5-fwk-lite-audio.md §3):
 * dhId=134217729 (PIN_IN_MIC), subtype="mic", attrs aligned with the standard
 * key set in daudio_handler.cpp:64-99 without any standard audio stack
 * dependency. Export name is GetAudioHardwareHandler() so the fwk daemon can
 * statically register it (contracts §2).
 */

#include "daudio_handler_lite.h"

#include "distributed_hardware_log.h"

#undef DH_LOG_TAG
#define DH_LOG_TAG "DAudioHandlerLite"

namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr const char *DH_ID_MIC = "134217729";
constexpr const char *SUBTYPE_MIC = "mic";
constexpr const char *DATA_TYPE_META = "meta";
constexpr const char *DATA_TYPE_FULL = "full";
constexpr int32_t SR5_SAMPLE_RATE = 48000;
constexpr int32_t SR5_CHANNEL_MASK = 2;
constexpr int32_t SR5_FORMAT_S16LE = 1;

std::string BuildMicAttrs(const std::string &dataType)
{
    return "{\"sampleRates\":[" + std::to_string(SR5_SAMPLE_RATE) +
        "],\"channelMasks\":[" + std::to_string(SR5_CHANNEL_MASK) +
        "],\"formats\":[" + std::to_string(SR5_FORMAT_S16LE) +
        "],\"codec\":[\"PCM\"],\"protocolVer\":\"2.0\",\"dataType\":\"" + dataType + "\"}";
}
} // namespace

int32_t AudioHandlerLite::Initialize()
{
    DHLOGI("Initialize audio hardware handler lite.");
    return 0;
}

std::vector<DHItem> AudioHandlerLite::QueryMeta()
{
    return BuildItems(DATA_TYPE_META);
}

std::vector<DHItem> AudioHandlerLite::Query()
{
    return BuildItems(DATA_TYPE_FULL);
}

std::vector<DHItem> AudioHandlerLite::BuildItems(const std::string &dataType) const
{
    std::vector<DHItem> items;
    DHItem item;
    item.dhId = DH_ID_MIC;
    item.subtype = SUBTYPE_MIC;
    item.attrs = BuildMicAttrs(dataType);
    items.emplace_back(item);
    DHLOGI("Query hardwareHandler success, dhType:0x2, size:%{public}zu", items.size());
    return items;
}

std::map<std::string, std::string> AudioHandlerLite::QueryExtraInfo()
{
    return std::map<std::string, std::string>();
}

bool AudioHandlerLite::IsSupportPlugin()
{
    return false;
}

void AudioHandlerLite::RegisterPluginListener(std::shared_ptr<PluginListener> listener)
{
    DHLOGD("Register plugin listener ignored by lite audio handler, listener null: %{public}d",
        listener == nullptr);
}

void AudioHandlerLite::UnRegisterPluginListener()
{
    DHLOGD("UnRegister plugin listener ignored by lite audio handler.");
}

IHardwareHandler *GetAudioHardwareHandler()
{
    static AudioHandlerLite instance;
    DHLOGI("GetAudioHardwareHandler lite.");
    return &instance;
}
} // namespace DistributedHardware
} // namespace OHOS