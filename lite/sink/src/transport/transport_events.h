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

#ifndef OHOS_DAUDIO_TRANSPORT_EVENTS_H
#define OHOS_DAUDIO_TRANSPORT_EVENTS_H

#include <cstdint>
#include <string>

namespace OHOS {
namespace DistributedHardware {
constexpr const char TRANSPORT_CONTROL_SESSION_NAME[] =
    "ohos.dhardware.daudio.dmic_sender.avtrans.control";
constexpr const char TRANSPORT_DATA_SESSION_NAME[] =
    "ohos.dhardware.daudio.dmic_sender.avtrans.data";
constexpr const char TRANSPORT_DATA_PEER_SESSION_NAME[] =
    "ohos.dhardware.daudio.dmic_receiver.avtrans.data";
constexpr const char TRANSPORT_PKG_NAME[] = "ohos.dhardware.daudio";

constexpr int32_t TRANSPORT_DATA_TYPE_BYTES = 2;
// Must match dsoftbus DATA_TYPE_VIDEO_STREAM (5), which is what the standard
// AVTransport uses for "*avtrans.data" channels. 4 is DATA_TYPE_RAW_STREAM and
// drives the lite FillP path that crashes the daemon.
constexpr int32_t TRANSPORT_DATA_TYPE_VIDEO_STREAM = 5;

constexpr int32_t TRANSPORT_QOS_MIN_BW = 40 * 1024 * 1024;
constexpr int32_t TRANSPORT_QOS_MAX_LATENCY = 4000;
constexpr int32_t TRANSPORT_QOS_MIN_LATENCY = 2000;

constexpr int32_t TRANSPORT_OK = 0;
constexpr int32_t TRANSPORT_ERR_PARAM = -1;
constexpr int32_t TRANSPORT_ERR_NOT_OPEN = -3;
constexpr int32_t TRANSPORT_ERR_CHANNEL = -6;

constexpr int32_t TRANSPORT_SHUTDOWN_REASON_LOCAL = 1;

enum TransportEventType : int32_t {
    EV_OPEN_MIC = 0,
    EV_CLOSE_MIC = 1,
    EV_PEER_CLOSED = 2,
    EV_ERROR = 3,
    // Control channel bind completed; dstDevId carries the peer networkId.
    // The controller sends NOTIFY_OPEN_CTRL_RESULT(5) from its worker thread.
    EV_CTRL_OPENED = 4
};

struct TransportEvent {
    TransportEventType type = EV_ERROR;
    uint64_t sessionId = 0;
    uint32_t msgType = 0U;
    std::string content;
    std::string dstDevId;
    int32_t errorCode = 0;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // OHOS_DAUDIO_TRANSPORT_EVENTS_H