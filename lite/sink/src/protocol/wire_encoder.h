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

#ifndef OHOS_DAUDIO_WIRE_ENCODER_H
#define OHOS_DAUDIO_WIRE_ENCODER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace OHOS {
namespace DistributedHardware {
constexpr int32_t WIRE_OK = 0;
constexpr int32_t WIRE_ERR_PARAM = -1;
constexpr int32_t WIRE_ERR_TOO_LONG = -2;
constexpr int32_t WIRE_ERR_ENCODING = -3;

constexpr uint32_t AVTRANS_DATA_META_TYPE_AUDIO = 0U;
constexpr size_t MAX_FRAME_BYTES = 7680U;
constexpr size_t MAX_CONTROL_BYTES = 1024U;
constexpr size_t MAX_EXT_BYTES = 65535U;
constexpr size_t MAX_DST_DEV_ID_BYTES = 64U;
constexpr int32_t DEFAULT_FRAME_MS = 20;

constexpr uint32_t NOTIFY_OPEN_CTRL_RESULT = 5U;
constexpr uint32_t OPEN_MIC = 21U;
constexpr uint32_t CLOSE_MIC = 22U;
constexpr uint32_t MIC_CLOSED = 24U;
constexpr uint32_t NOTIFY_OPEN_MIC_RESULT = 25U;
constexpr uint32_t NOTIFY_CLOSE_MIC_RESULT = 26U;

class WireEncoder {
public:
    static size_t ComputeFrameBytes(int32_t sampleRate, int32_t channels,
        int32_t frameMs = DEFAULT_FRAME_MS);
    static bool IsValidUtf8(const uint8_t *data, size_t len);

    int32_t EncodeFrame(const uint8_t *pcm, size_t len, int64_t ptsUs, uint32_t seq,
        std::vector<uint8_t> &outPayload, std::string &outExt) const;
    int32_t EncodeControl(uint32_t type, const std::string &contentJson,
        const std::string &dstDevId, std::string &out) const;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_DAUDIO_WIRE_ENCODER_H