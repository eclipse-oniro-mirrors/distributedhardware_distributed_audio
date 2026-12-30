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

#ifndef OHOS_DAUDIO_SINK_LITE_COMMON_H
#define OHOS_DAUDIO_SINK_LITE_COMMON_H

#include <cstddef>
#include <cstdint>

namespace OHOS {
namespace DistributedHardware {
constexpr int32_t DAUDIO_OK = 0;
constexpr int32_t DAUDIO_ERR_PARAM = -1;
constexpr int32_t DAUDIO_ERR_BUSY = -2;
constexpr int32_t DAUDIO_ERR_NOT_OPEN = -3;
constexpr int32_t DAUDIO_ERR_CAPTURE = -4;
constexpr int32_t DAUDIO_ERR_TIMEOUT = -5;
constexpr int32_t DAUDIO_ERR_CHANNEL = -6;
constexpr int32_t DAUDIO_ERR_QUEUE_FULL = -7;
constexpr int32_t DAUDIO_ERR_PERMISSION = -8;

constexpr int32_t DEFAULT_SAMPLE_RATE = 48000;
constexpr int32_t DEFAULT_CHANNELS = 2;
constexpr int32_t DEFAULT_BITS = 16;
constexpr int32_t DEFAULT_CAPTURE_FRAME_MS = 20;
constexpr uint32_t READ_TIMEOUT_THRESHOLD = 10;

struct CaptureFormat {
    int32_t sampleRate = DEFAULT_SAMPLE_RATE;
    int32_t channels = DEFAULT_CHANNELS;
    int32_t bits = DEFAULT_BITS;
    int32_t frameMs = DEFAULT_CAPTURE_FRAME_MS;
};

// frameBytes = sampleRate / 1000 * frameMs * channels * (bits / 8)
// Example: 48000 / 1000 * 20 * 2 * 2 = 3840 bytes.
inline size_t ComputeFrameBytes(const CaptureFormat &format)
{
    if (format.sampleRate <= 0 || format.channels <= 0 || format.bits <= 0 || format.frameMs <= 0) {
        return 0;
    }
    const size_t bytesPerSample = format.bits > 0 ? static_cast<size_t>(format.bits) / 8 : 0;
    if (bytesPerSample == 0) {
        return 0;
    }
    return static_cast<size_t>(format.sampleRate) / 1000U * static_cast<size_t>(format.frameMs) *
        static_cast<size_t>(format.channels) * bytesPerSample;
}

class ICaptureSource {
  public:
    virtual ~ICaptureSource() = default;

    // Opens the capture device and remembers the stream format.
    // Returns DAUDIO_OK on success, DAUDIO_ERR_BUSY when already opened.
    virtual int32_t Open(const CaptureFormat &format) = 0;

    // Starts capture after a successful Open; DAUDIO_ERR_NOT_OPEN otherwise.
    virtual int32_t Start() = 0;

    // Blocking read of one frame; DAUDIO_ERR_TIMEOUT on read timeout.
    virtual int32_t ReadFrame(uint8_t *buf, size_t len, size_t &read) = 0;

    // Idempotent stop; DAUDIO_ERR_NOT_OPEN when the source was never opened.
    virtual int32_t Stop() = 0;

    // Idempotent stop+release; the source must not be reused after Close.
    virtual int32_t Close() = 0;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_DAUDIO_SINK_LITE_COMMON_H