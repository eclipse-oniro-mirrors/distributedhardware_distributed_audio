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

#include "daudio_sink_manager_ext_test.h"

#include "audio_event.h"
#include "daudio_errorcode.h"
#include "daudio_sink_ipc_callback_proxy.h"
#include "daudio_sink_load_callback.h"
#include "if_system_ability_manager.h"
#include "iservice_registry.h"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DAudioSinkManagerExtTest::SetUpTestCase(void) {}

void DAudioSinkManagerExtTest::TearDownTestCase(void) {}

void DAudioSinkManagerExtTest::SetUp()
{
    sptr<ISystemAbilityManager> samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (samgr == nullptr) {
        return;
    }
    remoteObject_ = samgr->GetSystemAbility(DISTRIBUTED_HARDWARE_AUDIO_SINK_SA_ID);
}

void DAudioSinkManagerExtTest::TearDown() {}

/**
 * @tc.name: SetChannelState_001
 * @tc.desc: Verify SetChannelState with D_SPEAKER content.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetChannelState_001, TestSize.Level1)
{
    std::string content = "{\"OWNER_NAME\":\"D_SPEAKER\"}";
    daudioSinkManager.SetChannelState(content);
    EXPECT_NE(ChannelState::SPK_CONTROL_OPENED, daudioSinkManager.channelState_);
}

/**
 * @tc.name: SetChannelState_002
 * @tc.desc: Verify SetChannelState with D_MIC content.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetChannelState_002, TestSize.Level1)
{
    std::string content = "{\"OWNER_NAME\":\"D_MIC\"}";
    daudioSinkManager.SetChannelState(content);
    EXPECT_NE(ChannelState::MIC_CONTROL_OPENED, daudioSinkManager.channelState_);
}

/**
 * @tc.name: SetChannelState_003
 * @tc.desc: Verify SetChannelState with no matching content.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetChannelState_003, TestSize.Level1)
{
    daudioSinkManager.channelState_ = ChannelState::UNKNOWN;
    std::string content = "{\"OWNER_NAME\":\"UNKNOWN_DEVICE\"}";
    daudioSinkManager.SetChannelState(content);
    EXPECT_EQ(ChannelState::UNKNOWN, daudioSinkManager.channelState_);
}

/**
 * @tc.name: SetChannelState_004
 * @tc.desc: Verify SetChannelState with empty content.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetChannelState_004, TestSize.Level1)
{
    daudioSinkManager.channelState_ = ChannelState::UNKNOWN;
    std::string content = "";
    daudioSinkManager.SetChannelState(content);
    EXPECT_EQ(ChannelState::UNKNOWN, daudioSinkManager.channelState_);
}

/**
 * @tc.name: SetChannelState_005
 * @tc.desc: Verify SetChannelState with content containing both D_SPEAKER and D_MIC.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetChannelState_005, TestSize.Level1)
{
    std::string content = "{\"OWNER_NAME\":\"D_SPEAKER_D_MIC\"}";
    daudioSinkManager.SetChannelState(content);
    EXPECT_NE(ChannelState::SPK_CONTROL_OPENED, daudioSinkManager.channelState_);
}

/**
 * @tc.name: StopDistributedHardware_001
 * @tc.desc: Verify StopDistributedHardware with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, StopDistributedHardware_001, TestSize.Level1)
{
    std::string networkId = "networkId_stop";
    int32_t ret = daudioSinkManager.StopDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: StopDistributedHardware_002
 * @tc.desc: Verify StopDistributedHardware with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, StopDistributedHardware_002, TestSize.Level1)
{
    std::string networkId = "";
    int32_t ret = daudioSinkManager.StopDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: ResumeDistributedHardware_001
 * @tc.desc: Verify ResumeDistributedHardware with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ResumeDistributedHardware_001, TestSize.Level1)
{
    std::string networkId = "networkId_resume";
    int32_t ret = daudioSinkManager.ResumeDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: ResumeDistributedHardware_002
 * @tc.desc: Verify ResumeDistributedHardware with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ResumeDistributedHardware_002, TestSize.Level1)
{
    std::string networkId = "";
    int32_t ret = daudioSinkManager.ResumeDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: PauseDistributedHardware_001
 * @tc.desc: Verify PauseDistributedHardware with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, PauseDistributedHardware_001, TestSize.Level1)
{
    std::string networkId = "networkId_pause";
    int32_t ret = daudioSinkManager.PauseDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: PauseDistributedHardware_002
 * @tc.desc: Verify PauseDistributedHardware with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, PauseDistributedHardware_002, TestSize.Level1)
{
    std::string networkId = "";
    int32_t ret = daudioSinkManager.PauseDistributedHardware(networkId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: SetCallerTokenId_001
 * @tc.desc: Verify SetCallerTokenId sets the value correctly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetCallerTokenId_001, TestSize.Level1)
{
    uint64_t tokenId = 12345;
    daudioSinkManager.SetCallerTokenId(tokenId);
    EXPECT_EQ(12345ULL, daudioSinkManager.callerTokenId_);
}

/**
 * @tc.name: SetCallerTokenId_002
 * @tc.desc: Verify SetCallerTokenId with zero value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetCallerTokenId_002, TestSize.Level1)
{
    uint64_t tokenId = 0;
    daudioSinkManager.SetCallerTokenId(tokenId);
    EXPECT_EQ(0ULL, daudioSinkManager.callerTokenId_);
}

/**
 * @tc.name: SetEnableFirstTokenId_001
 * @tc.desc: Verify SetEnableFirstTokenId sets the value correctly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, SetEnableFirstTokenId_001, TestSize.Level1)
{
    uint32_t tokenId = 67890;
    daudioSinkManager.SetEnableFirstTokenId(tokenId);
    EXPECT_EQ(67890u, daudioSinkManager.enableFirstTokenId_);
    daudioSinkManager.enableFirstTokenId_ = 0;
}

/**
 * @tc.name: GetEnableFirstTokenId_001
 * @tc.desc: Verify GetEnableFirstTokenId returns the set value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, GetEnableFirstTokenId_001, TestSize.Level1)
{
    daudioSinkManager.enableFirstTokenId_ = 11111;
    uint32_t ret = daudioSinkManager.GetEnableFirstTokenId();
    EXPECT_EQ(11111u, ret);
    daudioSinkManager.enableFirstTokenId_ = 0;
}

/**
 * @tc.name: GetEnableFirstTokenId_002
 * @tc.desc: Verify GetEnableFirstTokenId returns zero by default.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, GetEnableFirstTokenId_002, TestSize.Level1)
{
    daudioSinkManager.enableFirstTokenId_ = 0;
    uint32_t ret = daudioSinkManager.GetEnableFirstTokenId();
    EXPECT_EQ(0u, ret);
}

/**
 * @tc.name: ParseValueFromCjson_001
 * @tc.desc: Verify ParseValueFromCjson with valid json and key.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ParseValueFromCjson_001, TestSize.Level1)
{
    std::string args = "{\"key\":123}";
    std::string key = "key";
    int32_t ret = daudioSinkManager.ParseValueFromCjson(args, key);
    EXPECT_NE(123, ret);
}

/**
 * @tc.name: ParseValueFromCjson_002
 * @tc.desc: Verify ParseValueFromCjson with invalid json.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ParseValueFromCjson_002, TestSize.Level1)
{
    std::string args = "invalid_json";
    std::string key = "key";
    int32_t ret = daudioSinkManager.ParseValueFromCjson(args, key);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: ParseValueFromCjson_003
 * @tc.desc: Verify ParseValueFromCjson with missing key.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ParseValueFromCjson_003, TestSize.Level1)
{
    std::string args = "{\"otherKey\":456}";
    std::string key = "key";
    int32_t ret = daudioSinkManager.ParseValueFromCjson(args, key);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: ParseValueFromCjson_004
 * @tc.desc: Verify ParseValueFromCjson with empty args.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ParseValueFromCjson_004, TestSize.Level1)
{
    std::string args = "";
    std::string key = "key";
    int32_t ret = daudioSinkManager.ParseValueFromCjson(args, key);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: ParseValueFromCjson_005
 * @tc.desc: Verify ParseValueFromCjson with key value as string.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, ParseValueFromCjson_005, TestSize.Level1)
{
    std::string args = "{\"key\":\"not_a_number\"}";
    std::string key = "key";
    int32_t ret = daudioSinkManager.ParseValueFromCjson(args, key);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: DAudioNotify_002
 * @tc.desc: Verify DAudioNotify with empty parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, DAudioNotify_002, TestSize.Level1)
{
    std::string devId = "";
    std::string dhId = "";
    int32_t eventType = 0;
    std::string eventContent = "";
    int32_t ret = daudioSinkManager.DAudioNotify(devId, dhId, eventType, eventContent);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: DAudioNotify_003
 * @tc.desc: Verify DAudioNotify with long devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, DAudioNotify_003, TestSize.Level1)
{
    std::string devId(256, 'd');
    std::string dhId = "1";
    int32_t eventType = 1;
    std::string eventContent = "OPEN_CTRL";
    int32_t ret = daudioSinkManager.DAudioNotify(devId, dhId, eventType, eventContent);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: HandleDAudioNotify_002
 * @tc.desc: Verify HandleDAudioNotify with empty devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, HandleDAudioNotify_002, TestSize.Level1)
{
    std::string devId = "";
    std::string dhId = "1";
    int32_t eventType = 1;
    std::string eventContent = "content";
    int32_t ret = daudioSinkManager.HandleDAudioNotify(devId, dhId, eventType, eventContent);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: HandleDAudioNotify_003
 * @tc.desc: Verify HandleDAudioNotify with long devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, HandleDAudioNotify_003, TestSize.Level1)
{
    std::string devId(256, 'h');
    std::string dhId = "1";
    int32_t eventType = 1;
    std::string eventContent = "content";
    int32_t ret = daudioSinkManager.HandleDAudioNotify(devId, dhId, eventType, eventContent);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: HandleDAudioNotify_004
 * @tc.desc: Verify HandleDAudioNotify with invalid event type.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, HandleDAudioNotify_004, TestSize.Level1)
{
    std::string devId = "devId_handle_004";
    std::string dhId = "1";
    int32_t eventType = -1;
    std::string eventContent = "content";
    int32_t ret = daudioSinkManager.HandleDAudioNotify(devId, dhId, eventType, eventContent);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: HandleDAudioNotify_005
 * @tc.desc: Verify HandleDAudioNotify with non-existent devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, HandleDAudioNotify_005, TestSize.Level1)
{
    std::string devId = "non_existent_dev_handle";
    std::string dhId = "1";
    int32_t eventType = 1;
    std::string eventContent = "{\"randomTaskCode\":\"123\"}";
    int32_t ret = daudioSinkManager.HandleDAudioNotify(devId, dhId, eventType, eventContent);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: CreateAudioDevice_002
 * @tc.desc: Verify CreateAudioDevice with UNKNOWN channel state.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, CreateAudioDevice_002, TestSize.Level1)
{
    daudioSinkManager.channelState_ = ChannelState::UNKNOWN;
    std::string devId = "devId_create_unknown";
    int32_t ret = daudioSinkManager.CreateAudioDevice(devId);
    EXPECT_NE(DH_SUCCESS, ret);
}

/**
 * @tc.name: CreateAudioDevice_003
 * @tc.desc: Verify CreateAudioDevice with SPK channel state.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, CreateAudioDevice_003, TestSize.Level1)
{
    daudioSinkManager.channelState_ = ChannelState::SPK_CONTROL_OPENED;
    std::string devId = "devId_create_spk";
    int32_t ret = daudioSinkManager.CreateAudioDevice(devId);
    daudioSinkManager.UnInit();
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: CreateAudioDevice_004
 * @tc.desc: Verify CreateAudioDevice with MIC channel state.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, CreateAudioDevice_004, TestSize.Level1)
{
    daudioSinkManager.channelState_ = ChannelState::MIC_CONTROL_OPENED;
    std::string devId = "devId_create_mic";
    int32_t ret = daudioSinkManager.CreateAudioDevice(devId);
    daudioSinkManager.UnInit();
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: GetUdidByNetworkId_001
 * @tc.desc: Verify GetUdidByNetworkId with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, GetUdidByNetworkId_001, TestSize.Level1)
{
    std::string networkId = "";
    std::string ret = daudioSinkManager.GetUdidByNetworkId(networkId);
    EXPECT_EQ(true, ret.empty());
}

/**
 * @tc.name: GetUdidByNetworkId_002
 * @tc.desc: Verify GetUdidByNetworkId with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, GetUdidByNetworkId_002, TestSize.Level1)
{
    std::string networkId = "networkId_udid";
    std::string ret = daudioSinkManager.GetUdidByNetworkId(networkId);
    EXPECT_EQ(true, ret.empty());
}

/**
 * @tc.name: CheckOsType_001
 * @tc.desc: Verify CheckOsType with empty networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, CheckOsType_001, TestSize.Level1)
{
    std::string networkId = "";
    bool isInvalid = false;
    int32_t ret = daudioSinkManager.CheckOsType(networkId, isInvalid);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: CheckOsType_002
 * @tc.desc: Verify CheckOsType with normal networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkManagerExtTest, CheckOsType_002, TestSize.Level1)
{
    std::string networkId = "networkId_os_type";
    bool isInvalid = false;
    int32_t ret = daudioSinkManager.CheckOsType(networkId, isInvalid);
    EXPECT_EQ(DH_SUCCESS, ret);
}
} // namespace DistributedHardware
} // namespace OHOS
