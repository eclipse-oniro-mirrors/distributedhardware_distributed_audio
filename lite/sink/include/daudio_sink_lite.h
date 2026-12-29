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

#ifndef OHOS_DAUDIO_SINK_LITE_H
#define OHOS_DAUDIO_SINK_LITE_H

#include <memory>
#include <mutex>
#include <string>

#include "audio_sink_controller.h"
#include "microphone_access_policy.h"
#include "idistributed_hardware_sink.h"

namespace OHOS {
namespace DistributedHardware {
/*
 * SR-5 lite AUDIO sink entry.
 * Implements the eight pure virtuals of the fwk-frozen IDistributedHardwareSink
 * face. Only InitSink/ReleaseSink/StopDistributedHardware carry SR-5 semantics;
 * the remaining operations are explicit safe no-ops (logged) because SR-5 does
 * not implement subscription/privacy/pause. StartSink/StopSink are the
 * synchronous OPEN_MIC/CLOSE_MIC capture controls consumed by the SR-6 control
 * channel and by the host test.
 */
class AudioSinkLite : public IDistributedHardwareSink {
public:
    AudioSinkLite();
    ~AudioSinkLite() = default;
    AudioSinkLite(const AudioSinkLite &) = delete;
    AudioSinkLite &operator=(const AudioSinkLite &) = delete;

    int32_t InitSink(const std::string &params) override;
    int32_t ReleaseSink() override;
    int32_t SubscribeLocalHardware(const std::string &dhId, const std::string &params) override;
    int32_t UnsubscribeLocalHardware(const std::string &dhId) override;
    int32_t RegisterPrivacyResources(std::shared_ptr<PrivacyResourcesListener> listener) override;
    int32_t PauseDistributedHardware(const std::string &networkId) override;
    int32_t ResumeDistributedHardware(const std::string &networkId) override;
    int32_t StopDistributedHardware(const std::string &networkId) override;

    int32_t SetAccessListener(sptr<IAccessListener> listener, int32_t &timeOut,
        const std::string &pkgName) override;
    int32_t RemoveAccessListener(const std::string &pkgName) override;
    int32_t SetAuthorizationResult(const std::string &requestId, bool granted) override;

    int32_t StartSink();
    int32_t StopSink();

private:
    std::shared_ptr<MicrophoneAccessPolicy> accessPolicy_;
    std::mutex mutex_;
    std::shared_ptr<AudioSinkController> controller_;
    bool initialized_ = false;
};

#ifdef __cplusplus
extern "C" {
#endif
__attribute__((visibility("default"))) IDistributedHardwareSink *GetAudioSinkHardwareHandler();
#ifdef __cplusplus
}
#endif
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_DAUDIO_SINK_LITE_H