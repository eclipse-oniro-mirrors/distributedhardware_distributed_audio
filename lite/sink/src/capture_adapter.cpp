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
 * audio_lite capture adapter (SR-5 TASK-5).
 * Maps the frozen ICaptureSource contract onto multimedia audio_lite
 * AudioCapturer. Kept free of audio_framework / av_codec / media_foundation.
 * Blocking reads are driven by the controller capture thread; GetMinFrameCount
 * is intentionally not used (lite returns 0).
 */

#include "capture_adapter.h"

#include <cstdio>
#include <exception>

#include "audio_capturer.h"
#include "distributed_hardware_log.h"
#include "media_errors.h"
#include "media_info.h"

#undef DH_LOG_TAG
#define DH_LOG_TAG "AudioLiteCaptureSource"

namespace OHOS {
namespace DistributedHardware {
namespace {
// The lite microphone adapter exposes its capture device under id 0.
constexpr const char *LOCAL_MIC_DEVICE_ID = "0";
// Keep rare initialization failures visible when the hilog ring is saturated.
void LogCaptureFailure(const char *stage, int32_t ret)
{
    std::fprintf(stderr, "[AudioLiteCaptureSource] failure stage=%s ret=%d\n", stage, ret);
}

int32_t MapReadError(int32_t ret)
{
    if (ret == OHOS::Media::ERR_INVALID_PARAM) {
        return DAUDIO_ERR_PARAM;
    }
    if (ret == OHOS::Media::ERR_ILLEGAL_STATE) {
        return DAUDIO_ERR_NOT_OPEN;
    }
    return DAUDIO_ERR_CAPTURE;
}
} // namespace

AudioLiteCaptureSource::AudioLiteCaptureSource() = default;

AudioLiteCaptureSource::~AudioLiteCaptureSource()
{
    (void)Close();
}

int32_t AudioLiteCaptureSource::Open(const CaptureFormat &format)
{
    if (opened_ || closed_) {
        DHLOGE("capture open failed: busy");
        return DAUDIO_ERR_BUSY;
    }
    if (format.sampleRate <= 0 || format.channels <= 0 || format.bits != DEFAULT_BITS ||
        format.frameMs <= 0) {
        DHLOGE("capture open failed: invalid format");
        return DAUDIO_ERR_PARAM;
    }
    frameBytes_ = ComputeFrameBytes(format);
    if (frameBytes_ == 0) {
        DHLOGE("capture open failed: zero frame bytes");
        return DAUDIO_ERR_PARAM;
    }

    DHLOGI("capture open enter, sampleRate:%{public}d channels:%{public}d bits:%{public}d "
        "frameMs:%{public}d frameBytes:%{public}zu",
        format.sampleRate, format.channels, format.bits, format.frameMs, frameBytes_);

    return ConstructAndConfigureCapturer(format);
}

int32_t AudioLiteCaptureSource::ConstructAndConfigureCapturer(const CaptureFormat &format)
{
    int32_t ret = DAUDIO_ERR_CAPTURE;
    const char *openStage = "construct";
    try {
        // Lite AudioCapturer can throw std::runtime_error when the audio capturer
        // server / iUnknown is unavailable. Never let it escape the worker thread.
        capturer_ = std::make_unique<OHOS::Audio::AudioCapturer>();
        DHLOGI("AudioCapturer constructed: ptrValid=%{public}d",
            capturer_ != nullptr ? 1 : 0);
        const OHOS::Audio::AudioCapturerInfo info = BuildCapturerInfo(format);
        LogCapturerInfoInput(info);
        openStage = "set-info";
        ret = capturer_->SetCapturerInfo(info);
        DHLOGI("SetCapturerInfo ret=%{public}d (0=SUCCESS)", ret);
    } catch (const std::exception &e) {
        LogCaptureFailure(openStage, DAUDIO_ERR_CAPTURE);
        DHLOGE("capture open failed: AudioCapturer exception: %{public}s", e.what());
        capturer_.reset();
        return DAUDIO_ERR_CAPTURE;
    } catch (...) {
        LogCaptureFailure(openStage, DAUDIO_ERR_CAPTURE);
        DHLOGE("capture open failed: AudioCapturer unknown exception");
        capturer_.reset();
        return DAUDIO_ERR_CAPTURE;
    }
    if (ret != OHOS::Media::SUCCESS) {
        LogSetInfoFailure(ret, format);
        capturer_.reset();
        return DAUDIO_ERR_CAPTURE;
    }
    format_ = format;
    opened_ = true;
    return DAUDIO_OK;
}

OHOS::Audio::AudioCapturerInfo AudioLiteCaptureSource::BuildCapturerInfo(const CaptureFormat &format)
{
    OHOS::Audio::AudioCapturerInfo info;
    info.inputSource = AUDIO_MIC;
    info.audioFormat = PCM;
    info.sampleRate = format.sampleRate;
    info.channelCount = format.channels;
    info.bitRate = format.sampleRate * format.channels * format.bits;
    info.streamType = TYPE_MEDIA;
    info.bitWidth = BIT_WIDTH_16;
    info.deviceId = LOCAL_MIC_DEVICE_ID;
    return info;
}

void AudioLiteCaptureSource::LogCapturerInfoInput(const OHOS::Audio::AudioCapturerInfo &info)
{
    DHLOGI("SetCapturerInfo input: inputSource=%{public}d audioFormat=%{public}d "
        "sampleRate=%{public}d channelCount=%{public}d bitRate=%{public}d "
        "streamType=%{public}d bitWidth=%{public}d",
        static_cast<int32_t>(info.inputSource), static_cast<int32_t>(info.audioFormat),
        info.sampleRate, static_cast<int32_t>(info.channelCount), info.bitRate,
        static_cast<int32_t>(info.streamType), static_cast<int32_t>(info.bitWidth));
}

void AudioLiteCaptureSource::LogSetInfoFailure(int32_t ret, const CaptureFormat &format)
{
    LogCaptureFailure("set-info", ret);
    DHLOGE("capture open failed: SetCapturerInfo ret=%{public}d sampleRate=%{public}d "
        "channels=%{public}d audioFormat=%{public}d inputSource=%{public}d "
        "streamType=%{public}d bitWidth=%{public}d",
        ret, format.sampleRate, format.channels, static_cast<int32_t>(PCM),
        static_cast<int32_t>(AUDIO_MIC), static_cast<int32_t>(TYPE_MEDIA),
        static_cast<int32_t>(BIT_WIDTH_16));
}

int32_t AudioLiteCaptureSource::Start()
{
    if (!opened_ || closed_) {
        return DAUDIO_ERR_NOT_OPEN;
    }
    if (started_) {
        return DAUDIO_ERR_BUSY;
    }
    DHLOGI("capture start enter: opened=%{public}d started=%{public}d capturer=%{public}d",
        opened_ ? 1 : 0, started_ ? 1 : 0, capturer_ != nullptr ? 1 : 0);
    if (capturer_ == nullptr) {
        LogCaptureFailure("start-null", DAUDIO_ERR_CAPTURE);
        DHLOGE("capture start failed: capturer null");
        return DAUDIO_ERR_CAPTURE;
    }
    const bool startRet = capturer_->Start();
    DHLOGI("capture start ret=%{public}d", startRet ? 1 : 0);
    if (!startRet) {
        LogCaptureFailure("start", 0);
        DHLOGE("capture start failed");
        return DAUDIO_ERR_CAPTURE;
    }
    started_ = true;
    DHLOGI("Start capturer.");
    return DAUDIO_OK;
}

int32_t AudioLiteCaptureSource::ReadFrame(uint8_t *buf, size_t len, size_t &read)
{
    read = 0;
    if (!started_ || closed_) {
        return DAUDIO_ERR_NOT_OPEN;
    }
    if (buf == nullptr || len < frameBytes_ || capturer_ == nullptr) {
        return DAUDIO_ERR_PARAM;
    }
    int32_t ret = capturer_->Read(buf, len, true);
    if (ret < 0) {
        DHLOGE("capture read failed, ret:%{public}d frameBytes=%{public}zu len=%{public}zu",
            ret, frameBytes_, len);
        return MapReadError(ret);
    }
    if (ret == 0) {
        return DAUDIO_ERR_TIMEOUT;
    }
    read = static_cast<size_t>(ret);
    return DAUDIO_OK;
}

int32_t AudioLiteCaptureSource::Stop()
{
    if (!opened_ || closed_) {
        return DAUDIO_ERR_NOT_OPEN;
    }
    if (!started_) {
        return DAUDIO_OK;
    }
    started_ = false;
    if (capturer_ == nullptr || !capturer_->Stop()) {
        DHLOGE("capture stop failed");
        return DAUDIO_ERR_CAPTURE;
    }
    DHLOGI("Stop capturer.");
    return DAUDIO_OK;
}

int32_t AudioLiteCaptureSource::Close()
{
    if (closed_) {
        return DAUDIO_OK;
    }
    int32_t stopResult = DAUDIO_OK;
    if (opened_ && started_) {
        stopResult = Stop();
    }
    if (capturer_ != nullptr) {
        (void)capturer_->Release();
        capturer_.reset();
    }
    opened_ = false;
    started_ = false;
    closed_ = true;
    DHLOGI("capture source closed");
    return stopResult;
}
} // namespace DistributedHardware
} // namespace OHOS