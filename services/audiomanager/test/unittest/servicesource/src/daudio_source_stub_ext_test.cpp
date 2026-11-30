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

#include "daudio_source_stub_ext_test.h"

#include "accesstoken_kit.h"
#include "ashmem.h"
#include "ipc_skeleton.h"
#include "tokenid_kit.h"

#include "daudio_constants.h"
#include "daudio_errorcode.h"
#include "daudio_ipc_callback_proxy.h"
#include "daudio_ipc_interface_code.h"
#include "daudio_log.h"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DAudioSourceStubExtTest::SetUpTestCase(void) {}

void DAudioSourceStubExtTest::TearDownTestCase(void) {}

void DAudioSourceStubExtTest::SetUp()
{
    uint32_t saId = 6666;
    bool runOnCreate = true;
    sourceStub_ = std::make_shared<DAudioSourceService>(saId, runOnCreate);
}

void DAudioSourceStubExtTest::TearDown()
{
    sourceStub_ = nullptr;
}

/**
 * @tc.name: OnRemoteRequest_002
 * @tc.desc: Verify OnRemoteRequest with valid token and INIT_SOURCE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_002, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::INIT_SOURCE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_003
 * @tc.desc: Verify OnRemoteRequest with valid token and RELEASE_SOURCE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_003, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::RELEASE_SOURCE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_004
 * @tc.desc: Verify OnRemoteRequest with valid token and REGISTER_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_004, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::REGISTER_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_005
 * @tc.desc: Verify OnRemoteRequest with valid token and UNREGISTER_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_005, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::UNREGISTER_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_006
 * @tc.desc: Verify OnRemoteRequest with valid token and CONFIG_DISTRIBUTED_HARDWARE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_006, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::CONFIG_DISTRIBUTED_HARDWARE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_007
 * @tc.desc: Verify OnRemoteRequest with valid token and DAUDIO_NOTIFY code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_007, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::DAUDIO_NOTIFY);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_008
 * @tc.desc: Verify OnRemoteRequest with valid token and UPDATE_WORKMODE code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_008, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::UPDATE_WORKMODE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_009
 * @tc.desc: Verify OnRemoteRequest with valid token and invalid code (default case).
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_009, TestSize.Level1)
{
    uint32_t code = 9999;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_010
 * @tc.desc: Verify OnRemoteRequest with valid token and zero code.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_010, TestSize.Level1)
{
    uint32_t code = 0;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_011
 * @tc.desc: Verify OnRemoteRequest with mismatched token descriptor.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_011, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::INIT_SOURCE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(u"ohos.distributedhardware.wrongdescriptor");
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_012
 * @tc.desc: Verify OnRemoteRequest with empty token.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_012, TestSize.Level1)
{
    uint32_t code = static_cast<uint32_t>(IDAudioSourceInterfaceCode::INIT_SOURCE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(u"");
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: ReleaseSourceInner_001
 * @tc.desc: Verify ReleaseSourceInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, ReleaseSourceInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->ReleaseSourceInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: UnregisterDistributedHardwareInner_001
 * @tc.desc: Verify UnregisterDistributedHardwareInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, UnregisterDistributedHardwareInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->UnregisterDistributedHardwareInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: DAudioNotifyInner_001
 * @tc.desc: Verify DAudioNotifyInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, DAudioNotifyInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->DAudioNotifyInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: UpdateDAudioWorkModeInner_001
 * @tc.desc: Verify UpdateDAudioWorkModeInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, UpdateDAudioWorkModeInner_001, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->UpdateDAudioWorkModeInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: UpdateDAudioWorkModeInner_002
 * @tc.desc: Verify UpdateDAudioWorkModeInner permission denied with params.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, UpdateDAudioWorkModeInner_002, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    data.WriteString("devId");
    data.WriteString("dhId");
    int32_t tmpFd = 1;
    data.WriteFileDescriptor(tmpFd);
    data.WriteInt32(1024);
    data.WriteUint32(0);
    data.WriteInt32(0);
    int32_t ret = sourceStub_->UpdateDAudioWorkModeInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: InitSourceInner_002
 * @tc.desc: Verify InitSourceInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, InitSourceInner_002, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->InitSourceInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: RegisterDistributedHardwareInner_002
 * @tc.desc: Verify RegisterDistributedHardwareInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, RegisterDistributedHardwareInner_002, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->RegisterDistributedHardwareInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: ConfigDistributedHardwareInner_002
 * @tc.desc: Verify ConfigDistributedHardwareInner permission denied path.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, ConfigDistributedHardwareInner_002, TestSize.Level1)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    int32_t ret = sourceStub_->ConfigDistributedHardwareInner(data, reply, option);
    EXPECT_EQ(ERR_DH_AUDIO_SA_PERMISSION_FAIED, ret);
}

/**
 * @tc.name: OnRemoteRequest_AllCodes
 * @tc.desc: Verify OnRemoteRequest with all valid codes in sequence.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_AllCodes, TestSize.Level1)
{
    std::vector<uint32_t> codes = {
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::INIT_SOURCE),
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::RELEASE_SOURCE),
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::REGISTER_DISTRIBUTED_HARDWARE),
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::UNREGISTER_DISTRIBUTED_HARDWARE),
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::CONFIG_DISTRIBUTED_HARDWARE),
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::DAUDIO_NOTIFY),
        static_cast<uint32_t>(IDAudioSourceInterfaceCode::UPDATE_WORKMODE),
    };
    for (uint32_t code : codes) {
        MessageParcel data;
        MessageParcel reply;
        MessageOption option;
        data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
        int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
        EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
    }
}

/**
 * @tc.name: OnRemoteRequest_LargeCode
 * @tc.desc: Verify OnRemoteRequest with very large code value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_LargeCode, TestSize.Level1)
{
    uint32_t code = 0xFFFFFFFF;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
    int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
    EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
}

/**
 * @tc.name: OnRemoteRequest_CodeBoundary
 * @tc.desc: Verify OnRemoteRequest with code boundary values around valid range.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSourceStubExtTest, OnRemoteRequest_CodeBoundary, TestSize.Level1)
{
    std::vector<uint32_t> boundaryCodes = {0, 1, 2, 3, 4, 5, 6, 7};
    for (uint32_t code : boundaryCodes) {
        MessageParcel data;
        MessageParcel reply;
        MessageOption option;
        data.WriteInterfaceToken(DAudioSourceStub::GetDescriptor());
        int32_t ret = sourceStub_->OnRemoteRequest(code, data, reply, option);
        EXPECT_NE(ERR_DH_AUDIO_SA_INVALID_INTERFACE_TOKEN, ret);
    }
}
} // namespace DistributedHardware
} // namespace OHOS
