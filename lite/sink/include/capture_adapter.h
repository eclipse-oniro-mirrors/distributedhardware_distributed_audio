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

#ifndef OHOS_AUDIO_LITE_CAPTURE_SOURCE_H
#define OHOS_AUDIO_LITE_CAPTURE_SOURCE_H

#include <atomic>
#include <memory>

#include "daudio_sink_lite_common.h"

namespace OHOS {
namespace Audio {
class AudioCapturer;
struct AudioCapturerInfo;
} // namespace Audio

namespace DistributedHardware {
/*
 * ICaptureSource backed by multimedia audio_lite AudioCapturer.
 * SR-5 only opens/starts/stops capture; frames are read and discarded by the
 * controller (no buffering or transmission -- those belong to SR-6).
 */
class AudioLiteCaptureSource : public ICaptureSource {
public:
    AudioLiteCaptureSource();
    ~AudioLiteCaptureSource() override;
    AudioLiteCaptureSource(const AudioLiteCaptureSource &) = delete;
    AudioLiteCaptureSource &operator=(const AudioLiteCaptureSource &) = delete;

    int32_t Open(const CaptureFormat &format) override;
    int32_t Start() override;
    int32_t ReadFrame(uint8_t *buf, size_t len, size_t &read) override;
    int32_t Stop() override;
    int32_t Close() override;

private:
    int32_t ConstructAndConfigureCapturer(const CaptureFormat &format);
    OHOS::Audio::AudioCapturerInfo BuildCapturerInfo(const CaptureFormat &format);
    void LogCapturerInfoInput(const OHOS::Audio::AudioCapturerInfo &info);
    void LogSetInfoFailure(int32_t ret, const CaptureFormat &format);
    std::unique_ptr<OHOS::Audio::AudioCapturer> capturer_;
    CaptureFormat format_;
    size_t frameBytes_ = 0;
    // Atomic: a teardown Stop may race a ReadFrame check. capturer_ lifetime is
    // guarded by the controller's join-before-Stop/Close discipline.
    std::atomic<bool> opened_{false};
    std::atomic<bool> started_{false};
    std::atomic<bool> closed_{false};
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_AUDIO_LITE_CAPTURE_SOURCE_H