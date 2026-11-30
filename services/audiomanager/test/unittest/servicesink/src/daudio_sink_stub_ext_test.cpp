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

#include "daudio_sink_stub_ext_test.h"

#include "accesstoken_kit.h"
#include "ipc_skeleton.h"
#include "tokenid_kit.h"

#include "audio_event.h"
#include "daudio_constants.h"
#include "daudio_errorcode.h"
#include "daudio_ipc_interface_code.h"
#include "daudio_sink_ipc_callback_proxy.h"
#include "daudio_sink_load_callback.h"
#include "daudio_log.h"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DAudioSinkStubExtTest::SetUpTestCase(void) {}

void DAudioSinkStubExtTest::TearDownTestCase(void) {}

void DAudioSinkStubExtTest::SetUp()
{
    uint32_t saId = 6666;
    bool runOnCreate = true;
    sinkStub_ = std::make_shared<DAudioSinkService>(saId, runOnCreate);
}

void DAudioSinkStubExtTest::TearDown()
{
    sinkStub_ = nullptr;
}

/**
 * @tc.name: OnRemoteRequest_002
 * @tc.desc: Verify OnRemoteRequest with valid token and INIT_SINK code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_002, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::INIT_SINK);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_003
 * @tc.desc: Verify OnRemoteRequest with valid token and RELEASE_SINK code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_003, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::RELEASE_SINK);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_004
 * @tc.desc: Verify OnRemoteRequest with valid token and SUBSCRIBE_LOCAL_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_004, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::SUBSCRIBE_LOCAL_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_005
 * @tc.desc: Verify OnRemoteRequest with valid token and UNSUBSCRIBE_LOCAL_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_005, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::UNSUBSCRIBE_LOCAL_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_006
 * @tc.desc: Verify OnRemoteRequest with valid token and DAUDIO_NOTIFY code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_006, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::DAUDIO_NOTIFY);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_007
 * @tc.desc: Verify OnRemoteRequest with valid token and PAUSE_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_007, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::PAUSE_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_008
 * @tc.desc: Verify OnRemoteRequest with valid token and RESUME_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_008, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::RESUME_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_009
 * @tc.desc: Verify OnRemoteRequest with valid token and STOP_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_009, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::STOP_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_010
 * @tc.desc: Verify OnRemoteRequest with valid token and SET_ACCESS_LISTENER code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_010, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::SET_ACCESS_LISTENER);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_011
 * @tc.desc: Verify OnRemoteRequest with valid token and REMOVE_ACCESS_LISTENER code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_011, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::REMOVE_ACCESS_LISTENER);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_012
 * @tc.desc: Verify OnRemoteRequest with valid token and SET_AUTHORIZATION_RESULT code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_012, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::SET_AUTHORIZATION_RESULT);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_013
 * @tc.desc: Verify OnRemoteRequest with valid token and CONFIG_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_013, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::CONFIG_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_014
 * @tc.desc: Verify OnRemoteRequest with valid token and invalid code (default case).
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_014, TestSize.Level1)
{
    uint32_t code = 9999;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_015
 * @tc.desc: Verify OnRemoteRequest with mismatched token descriptor.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_015, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::INIT_SINK);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(u"ohos.distributedhardware.wrongdescriptor");
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_016
 * @tc.desc: Verify OnRemoteRequest with empty token.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_016, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSinkInterfaceCode::INIT_SINK);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(u"");
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: ReleaseSinkInner_001
 * @tc.desc: Verify ReleaseSinkInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, ReleaseSinkInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->ReleaseSinkInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: UnsubscribeLocalHardwareInner_001
 * @tc.desc: Verify UnsubscribeLocalHardwareInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, UnsubscribeLocalHardwareInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->UnsubscribeLocalHardwareInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: DAudioNotifyInner_001
 * @tc.desc: Verify DAudioNotifyInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, DAudioNotifyInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->DAudioNotifyInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: ResumeDistributedHardwareInner_001
 * @tc.desc: Verify ResumeDistributedHardwareInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, ResumeDistributedHardwareInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->ResumeDistributedHardwareInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: StopDistributedHardwareInner_001
 * @tc.desc: Verify StopDistributedHardwareInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, StopDistributedHardwareInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->StopDistributedHardwareInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: RemoveAccessListenerInner_001
 * @tc.desc: Verify RemoveAccessListenerInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, RemoveAccessListenerInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->RemoveAccessListenerInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: SetAuthorizationResultInner_001
 * @tc.desc: Verify SetAuthorizationResultInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, SetAuthorizationResultInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sinkStub_->SetAuthorizationResultInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: OnRemoteRequest_AllCodes
 * @tc.desc: Verify OnRemoteRequest with all valid codes in sequence.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_AllCodes, TestSize.Level1)
{
    std::vector<uint32_t> codes = {
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::INIT_SINK),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::RELEASE_SINK),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::SUBSCRIBE_LOCAL_HARDWARE),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::UNSUBSCRIBE_LOCAL_HARDWARE),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::DAUDIO_NOTIFY),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::PAUSE_DISTRIBUTED_HARDWARE),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::RESUME_DISTRIBUTED_HARDWARE),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::STOP_DISTRIBUTED_HARDWARE),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::SET_ACCESS_LISTENER),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::REMOVE_ACCESS_LISTENER),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::SET_AUTHORIZATION_RESULT),
        static_cast<uint32_t>(IDAudioSinkInterfaceCode::CONFIG_DISTRIBUTED_HARDWARE),
    };
    for (uint32_t code : codes) {
        MessageParcel data;
        MessageParcel reply;
        MessageOption option;
        data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
        int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
        EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
    }
}

/**
 * @tc.name: OnRemoteRequest_LargeCode
 * @tc.desc: Verify OnRemoteRequest with very large code value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_LargeCode, TestSize.Level1)
{
    uint32_t code = 0xFFFFFFFF;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
    int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_CodeBoundary
 * @tc.desc: Verify OnRemoteRequest with code boundary values.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkStubExtTest, OnRemoteRequest_CodeBoundary, TestSize.Level1)
{
    for (uint32_t code = 0; code <= 12; code++) {
        MessageParcel data;
        MessageParcel reply;
        MessageOption option;
        data.WriteInterfaceToken(DAudioSinkStub::GetDescriptor());
        int32_t ret = sinkStub_->OnRemoteRequest(code, data, reply, option);
        EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
    }
}
} // namespace DistributedHardware
} // namespace OHOS
