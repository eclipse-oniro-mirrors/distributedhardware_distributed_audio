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

#ifndef OHOS_DAUDIO_BOUNDED_FRAME_QUEUE_H
#define OHOS_DAUDIO_BOUNDED_FRAME_QUEUE_H

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

namespace OHOS {
namespace DistributedHardware {
constexpr size_t DEFAULT_FRAME_QUEUE_MAX_BYTES = 262144U;
constexpr size_t DEFAULT_FRAME_QUEUE_MAX_FRAMES = 16U;

constexpr int32_t QUEUE_OK = 0;
constexpr int32_t QUEUE_ERR_PARAM = -1;
constexpr int32_t QUEUE_ERR_TIMEOUT = -5;
constexpr int32_t QUEUE_ERR_TOO_LONG = -8;
constexpr int32_t QUEUE_ERR_STOPPED = -9;

struct AudioFrame {
    std::vector<uint8_t> payload;
    int64_t ptsUs = 0;
    uint32_t seq = 0;
};

class BoundedFrameQueue {
public:
    explicit BoundedFrameQueue(size_t maxBytes = DEFAULT_FRAME_QUEUE_MAX_BYTES,
        size_t maxFrames = DEFAULT_FRAME_QUEUE_MAX_FRAMES);
    ~BoundedFrameQueue();
    BoundedFrameQueue(const BoundedFrameQueue &) = delete;
    BoundedFrameQueue &operator=(const BoundedFrameQueue &) = delete;

    int32_t Push(const uint8_t *data, size_t len, int64_t ptsUs, uint32_t seq);
    int32_t Pop(AudioFrame &frame, int32_t timeoutMs);

    size_t Size() const;
    size_t Bytes() const;
    uint64_t DropCount() const;
    size_t MaxBytes() const;
    size_t MaxFrames() const;
    bool IsStopped() const;

    void Clear();
    void Stop();

private:
    struct Entry {
        size_t len = 0U;
        int64_t ptsUs = 0;
        uint32_t seq = 0U;
    };

    void DropOldestLocked();
    void WriteRingLocked(const uint8_t *data, size_t len);
    void ReadRingLocked(uint8_t *data, size_t len);

    bool valid_ = false;
    size_t maxBytes_ = 0U;
    size_t maxFrames_ = 0U;
    std::vector<uint8_t> ring_;
    std::vector<Entry> entries_;
    size_t readPos_ = 0U;
    size_t writePos_ = 0U;
    size_t head_ = 0U;
    size_t count_ = 0U;
    size_t usedBytes_ = 0U;
    uint64_t dropCount_ = 0U;
    bool stopped_ = false;
    mutable std::mutex mutex_;
    std::condition_variable notEmpty_;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_DAUDIO_BOUNDED_FRAME_QUEUE_H
