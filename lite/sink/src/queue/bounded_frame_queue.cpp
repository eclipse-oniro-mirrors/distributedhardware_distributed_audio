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

#include "bounded_frame_queue.h"

#include <chrono>
#include <algorithm>

namespace OHOS {
namespace DistributedHardware {
BoundedFrameQueue::BoundedFrameQueue(size_t maxBytes, size_t maxFrames)
    : valid_(maxBytes != 0U && maxFrames != 0U),
      maxBytes_(maxBytes),
      maxFrames_(maxFrames)
{
    if (valid_) {
        ring_.resize(maxBytes_);
        entries_.resize(maxFrames_);
    }
}

BoundedFrameQueue::~BoundedFrameQueue()
{
    Stop();
}

int32_t BoundedFrameQueue::Push(const uint8_t *data, size_t len, int64_t ptsUs, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!valid_) {
        return QUEUE_ERR_PARAM;
    }
    if (stopped_) {
        return QUEUE_ERR_STOPPED;
    }
    if (data == nullptr || len == 0U) {
        return QUEUE_ERR_PARAM;
    }
    if (len > maxBytes_) {
        return QUEUE_ERR_TOO_LONG;
    }
    while (count_ > 0U && (count_ >= maxFrames_ || usedBytes_ + len > maxBytes_)) {
        DropOldestLocked();
    }
    if (count_ >= maxFrames_ || usedBytes_ + len > maxBytes_) {
        return QUEUE_ERR_TOO_LONG;
    }

    Entry entry;
    entry.len = len;
    entry.ptsUs = ptsUs;
    entry.seq = seq;
    entries_[(head_ + count_) % maxFrames_] = entry;
    WriteRingLocked(data, len);
    ++count_;
    usedBytes_ += len;
    notEmpty_.notify_one();
    return QUEUE_OK;
}

int32_t BoundedFrameQueue::Pop(AudioFrame &frame, int32_t timeoutMs)
{
    frame.payload.clear();
    frame.ptsUs = 0;
    frame.seq = 0U;
    if (!valid_ || timeoutMs < 0) {
        return QUEUE_ERR_PARAM;
    }

    std::unique_lock<std::mutex> lock(mutex_);
    if (count_ == 0U) {
        if (stopped_) {
            return QUEUE_ERR_STOPPED;
        }
        if (timeoutMs == 0) {
            return QUEUE_ERR_TIMEOUT;
        }
        const bool ready = notEmpty_.wait_for(lock, std::chrono::milliseconds(timeoutMs),
            [this]() { return count_ > 0U || stopped_; });
        if (!ready) {
            return QUEUE_ERR_TIMEOUT;
        }
        if (count_ == 0U) {
            return QUEUE_ERR_STOPPED;
        }
    }

    const Entry entry = entries_[head_];
    frame.payload.resize(entry.len);
    ReadRingLocked(frame.payload.data(), entry.len);
    frame.ptsUs = entry.ptsUs;
    frame.seq = entry.seq;
    head_ = (head_ + 1U) % maxFrames_;
    --count_;
    usedBytes_ -= entry.len;
    return QUEUE_OK;
}

size_t BoundedFrameQueue::Size() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return count_;
}

size_t BoundedFrameQueue::Bytes() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return usedBytes_;
}

uint64_t BoundedFrameQueue::DropCount() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return dropCount_;
}

size_t BoundedFrameQueue::MaxBytes() const
{
    return maxBytes_;
}

size_t BoundedFrameQueue::MaxFrames() const
{
    return maxFrames_;
}

bool BoundedFrameQueue::IsStopped() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return stopped_;
}

void BoundedFrameQueue::Clear()
{
    std::lock_guard<std::mutex> lock(mutex_);
    readPos_ = 0U;
    writePos_ = 0U;
    head_ = 0U;
    count_ = 0U;
    usedBytes_ = 0U;
    dropCount_ = 0U;
}

void BoundedFrameQueue::Stop()
{
    std::lock_guard<std::mutex> lock(mutex_);
    stopped_ = true;
    notEmpty_.notify_all();
}

void BoundedFrameQueue::DropOldestLocked()
{
    const Entry entry = entries_[head_];
    readPos_ = (readPos_ + entry.len) % maxBytes_;
    usedBytes_ -= entry.len;
    head_ = (head_ + 1U) % maxFrames_;
    --count_;
    ++dropCount_;
}

void BoundedFrameQueue::WriteRingLocked(const uint8_t *data, size_t len)
{
    const size_t first = (len < maxBytes_ - writePos_) ? len : (maxBytes_ - writePos_);
    if (first > 0U) {
        std::copy(data, data + first, ring_.begin() + writePos_);
    }
    if (len > first) {
        std::copy(data + first, data + len, ring_.begin());
    }
    writePos_ = (writePos_ + len) % maxBytes_;
}

void BoundedFrameQueue::ReadRingLocked(uint8_t *data, size_t len)
{
    const size_t first = (len < maxBytes_ - readPos_) ? len : (maxBytes_ - readPos_);
    if (first > 0U) {
        std::copy(ring_.begin() + readPos_, ring_.begin() + readPos_ + first, data);
    }
    if (len > first) {
        std::copy(ring_.begin(), ring_.begin() + (len - first), data + first);
    }
    readPos_ = (readPos_ + len) % maxBytes_;
}
} // namespace DistributedHardware
} // namespace OHOS
