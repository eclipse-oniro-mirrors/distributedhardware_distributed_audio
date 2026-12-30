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

#pragma once
#include <cstdint>
extern "C" {
enum TransDataType { HOST_BYTES = 2 };
enum ShutdownReason { HOST_REMOTE_CLOSE = 0 };
enum { QOS_TYPE_MIN_BW, QOS_TYPE_MAX_LATENCY, QOS_TYPE_MIN_LATENCY };
struct QosTV {
    int32_t qos;
    int32_t value;
};
struct SocketInfo {
    char *name;
    char *peerName;
    char *peerNetworkId;
    char *pkgName;
    TransDataType dataType;
};
struct PeerSocketInfo {
    char *name;
    char *networkId;
    char *pkgName;
    TransDataType dataType;
};
struct StreamData {
    char *buf;
    int32_t bufLen;
};
struct StreamFrameInfo {
    int32_t reserved;
};
struct ISocketListener {
    void (*OnBind)(int32_t, PeerSocketInfo);
    void (*OnShutdown)(int32_t, ShutdownReason);
    void (*OnBytes)(int32_t, const void *, uint32_t);
    void (*OnError)(int32_t, int32_t);
};
int32_t Socket(SocketInfo info);
int32_t Listen(int32_t, const QosTV *, uint32_t, const ISocketListener *);
int32_t Bind(int32_t, const QosTV *, uint32_t, const ISocketListener *);
void Shutdown(int32_t);
int32_t SendBytes(int32_t, const void *, uint32_t);
int32_t SendStream(int32_t, const StreamData *, const StreamData *, const StreamFrameInfo *);
}
