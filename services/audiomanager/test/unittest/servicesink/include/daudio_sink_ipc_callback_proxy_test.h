/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef DAUDIO_SINK_IPC_CALLBACK_PROXY_TEST_H
#define DAUDIO_SINK_IPC_CALLBACK_PROXY_TEST_H

#include <gtest/gtest.h>

#include "daudio_errorcode.h"
#include "idaudio_sink_ipc_callback.h"
#include "iremote_broker.h"
#include "iremote_proxy.h"
#include "iremote_stub.h"

namespace OHOS {
namespace DistributedHardware {
class TestSinkIpcCallbackStub : public IRemoteStub<IDAudioSinkIpcCallback> {
public:
    TestSinkIpcCallbackStub() : IRemoteStub(true) {}
    ~TestSinkIpcCallbackStub() = default;

    int32_t OnRemoteRequest(uint32_t code, MessageParcel &data, MessageParcel &reply,
        MessageOption &option) override
    {
        data.ReadInterfaceToken();
        reply.WriteInt32(DH_SUCCESS);
        reply.WriteBool(true);
        reply.WriteBool(false);
        return DH_SUCCESS;
    }

    int32_t OnNotifyResourceInfo(const ResourceEventType &type, const std::string &subType,
        const std::string &networkId, bool &isSensitive, bool &isSameAccount) override
    {
        return DH_SUCCESS;
    }
};

class DAudioSinkIpcCallbackProxyTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    sptr<IRemoteObject> remoteObject_ = nullptr;
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // DAUDIO_SINK_IPC_CALLBACK_PROXY_TEST_H
