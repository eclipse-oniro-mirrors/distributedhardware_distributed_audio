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

#include "daudio_sink_dev_ext_test.h"

#include "audio_event.h"
#include "daudio_constants.h"
#include "daudio_errorcode.h"
#include "daudio_log.h"
#include "daudio_sink_manager.h"
#include "daudio_sink_ipc_callback_proxy.h"
#include "daudio_sink_load_callback.h"
#include "iservice_registry.h"

#undef DH_LOG_TAG
#define DH_LOG_TAG "DAudioSinkDevExtTest"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DAudioSinkDevExtTest::SetUpTestCase(void) {}

void DAudioSinkDevExtTest::TearDownTestCase(void) {}

void DAudioSinkDevExtTest::SetUp()
{
    std::string networkId = "networkId_ext";
    std::string params = "params";
    samgr_ = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (samgr_ == nullptr) {
        return;
    }
    sptr<DAudioSinkLoadCallback> loadCallback(new DAudioSinkLoadCallback(params));
    samgr_->LoadSystemAbility(DISTRIBUTED_HARDWARE_AUDIO_SINK_SA_ID, loadCallback);
    sptr<IRemoteObject> remoteObject = samgr_->GetSystemAbility(DISTRIBUTED_HARDWARE_AUDIO_SINK_SA_ID);
    if (remoteObject == nullptr) {
        return;
    }
    sptr<DAudioSinkIpcCallbackProxy> dAudioSinkIpcCallbackProxy(new DAudioSinkIpcCallbackProxy(remoteObject));
    sinkDev_ = std::make_shared<DAudioSinkDev>(networkId, dAudioSinkIpcCallbackProxy);
}

void DAudioSinkDevExtTest::TearDown()
{
    if (samgr_ != nullptr) {
        samgr_->UnloadSystemAbility(DISTRIBUTED_HARDWARE_AUDIO_SINK_SA_ID);
    }
    sinkDev_ = nullptr;
}

/**
 * @tc.name: ResumeDistributedHardware_001
 * @tc.desc: Verify ResumeDistributedHardware with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, ResumeDistributedHardware_001, TestSize.Level1)
{
    std::string networkId = "networkId_resume";
    int32_t ret = sinkDev_->ResumeDistributedHardware(networkId);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: ResumeDistributedHardware_002
 * @tc.desc: Verify ResumeDistributedHardware with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, ResumeDistributedHardware_002, TestSize.Level1)
{
    std::string networkId = "";
    int32_t ret = sinkDev_->ResumeDistributedHardware(networkId);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: StopDistributedHardware_001
 * @tc.desc: Verify StopDistributedHardware with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, StopDistributedHardware_001, TestSize.Level1)
{
    std::string networkId = "networkId_stop";
    int32_t ret = sinkDev_->StopDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: StopDistributedHardware_002
 * @tc.desc: Verify StopDistributedHardware with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, StopDistributedHardware_002, TestSize.Level1)
{
    std::string networkId = "";
    int32_t ret = sinkDev_->StopDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: PauseDistributedHardware_001
 * @tc.desc: Verify PauseDistributedHardware with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, PauseDistributedHardware_001, TestSize.Level1)
{
    std::string networkId = "networkId_pause";
    int32_t ret = sinkDev_->PauseDistributedHardware(networkId);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: PauseDistributedHardware_002
 * @tc.desc: Verify PauseDistributedHardware with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, PauseDistributedHardware_002, TestSize.Level1)
{
    std::string networkId = "";
    int32_t ret = sinkDev_->PauseDistributedHardware(networkId);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: SetUserId_001
 * @tc.desc: Verify SetUserId sets the value correctly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetUserId_001, TestSize.Level1)
{
    int32_t userId = 100;
    sinkDev_->SetUserId(userId);
    EXPECT_EQ(100, sinkDev_->userId_);
}

/**
 * @tc.name: SetUserId_002
 * @tc.desc: Verify SetUserId with negative value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetUserId_002, TestSize.Level1)
{
    int32_t userId = -1;
    sinkDev_->SetUserId(userId);
    EXPECT_EQ(-1, sinkDev_->userId_);
}

/**
 * @tc.name: SetTokenId_001
 * @tc.desc: Verify SetTokenId sets the value correctly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetTokenId_001, TestSize.Level1)
{
    int32_t tokenId = 12345;
    sinkDev_->SetTokenId(tokenId);
    EXPECT_EQ(12345u, sinkDev_->tokenId_);
}

/**
 * @tc.name: SetTokenId_002
 * @tc.desc: Verify SetTokenId with zero value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetTokenId_002, TestSize.Level1)
{
    int32_t tokenId = 0;
    sinkDev_->SetTokenId(tokenId);
    EXPECT_EQ(0u, sinkDev_->tokenId_);
}

/**
 * @tc.name: SetAccountId_001
 * @tc.desc: Verify SetAccountId sets the value correctly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetAccountId_001, TestSize.Level1)
{
    std::string accountId = "account_123";
    sinkDev_->SetAccountId(accountId);
    EXPECT_EQ("account_123", sinkDev_->accountId_);
}

/**
 * @tc.name: SetAccountId_002
 * @tc.desc: Verify SetAccountId with empty value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetAccountId_002, TestSize.Level1)
{
    std::string accountId = "";
    sinkDev_->SetAccountId(accountId);
    EXPECT_EQ("", sinkDev_->accountId_);
}

/**
 * @tc.name: SetSinkTokenId_001
 * @tc.desc: Verify SetSinkTokenId sets the value correctly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetSinkTokenId_001, TestSize.Level1)
{
    uint64_t tokenId = 98765;
    sinkDev_->SetSinkTokenId(tokenId);
    EXPECT_EQ(98765ULL, sinkDev_->sinkTokenId_);
}

/**
 * @tc.name: SetSinkTokenId_002
 * @tc.desc: Verify SetSinkTokenId with zero value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, SetSinkTokenId_002, TestSize.Level1)
{
    uint64_t tokenId = 0;
    sinkDev_->SetSinkTokenId(tokenId);
    EXPECT_EQ(0ULL, sinkDev_->sinkTokenId_);
}

/**
 * @tc.name: InitAVTransEngines_002
 * @tc.desc: Verify InitAVTransEngines with UNKNOWN channel state.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, InitAVTransEngines_002, TestSize.Level1)
{
    ChannelState channelState = ChannelState::UNKNOWN;
    IAVEngineProvider *providerPtr = nullptr;
    int32_t ret = sinkDev_->InitAVTransEngines(channelState, providerPtr);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: InitAVTransEngines_003
 * @tc.desc: Verify InitAVTransEngines with SPK channel state and null provider.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, InitAVTransEngines_003, TestSize.Level1)
{
    ChannelState channelState = ChannelState::SPK_CONTROL_OPENED;
    IAVEngineProvider *providerPtr = nullptr;
    int32_t ret = sinkDev_->InitAVTransEngines(channelState, providerPtr);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: InitAVTransEngines_004
 * @tc.desc: Verify InitAVTransEngines with MIC channel state and null provider.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, InitAVTransEngines_004, TestSize.Level1)
{
    ChannelState channelState = ChannelState::MIC_CONTROL_OPENED;
    IAVEngineProvider *providerPtr = nullptr;
    int32_t ret = sinkDev_->InitAVTransEngines(channelState, providerPtr);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: IsIdenticalAccount_002
 * @tc.desc: Verify IsIdenticalAccount with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, IsIdenticalAccount_002, TestSize.Level1)
{
    std::string networkId = "";
    bool ret = sinkDev_->IsIdenticalAccount(networkId);
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: IsIdenticalAccount_003
 * @tc.desc: Verify IsIdenticalAccount with very long networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, IsIdenticalAccount_003, TestSize.Level1)
{
    std::string networkId(1024, 'n');
    bool ret = sinkDev_->IsIdenticalAccount(networkId);
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: CheckAclRight_003
 * @tc.desc: Verify CheckAclRight with userId -1.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, CheckAclRight_003, TestSize.Level1)
{
    sinkDev_->userId_ = -1;
    bool ret = sinkDev_->CheckAclRight();
    EXPECT_EQ(true, ret);
}

/**
 * @tc.name: ResolveEnableUser_001
 * @tc.desc: Verify ResolveEnableUser with default values.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, ResolveEnableUser_001, TestSize.Level1)
{
    int32_t userId = -1;
    uint32_t enableTokenId = 0;
    bool ret = sinkDev_->ResolveEnableUser(userId, enableTokenId);
    EXPECT_EQ(true, ret);
}

/**
 * @tc.name: ResolveEnableUser_002
 * @tc.desc: Verify ResolveEnableUser with valid userId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkDevExtTest, ResolveEnableUser_002, TestSize.Level1)
{
    int32_t userId = 100;
    uint32_t enableTokenId = 0;
    bool ret = sinkDev_->ResolveEnableUser(userId, enableTokenId);
    EXPECT_EQ(true, ret);
}
} // namespace DistributedHardware
} // namespace OHOS
