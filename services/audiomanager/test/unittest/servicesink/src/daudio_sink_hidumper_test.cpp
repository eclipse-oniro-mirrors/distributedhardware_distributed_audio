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

#include "daudio_sink_hidumper_test.h"

#include "daudio_constants.h"
#include "daudio_errorcode.h"
#include "daudio_log.h"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DaudioSinkHidumperTest::SetUpTestCase(void) {}

void DaudioSinkHidumperTest::TearDownTestCase(void) {}

void DaudioSinkHidumperTest::SetUp()
{
    hidumper_.dumpAudioDataFlag_ = false;
}

void DaudioSinkHidumperTest::TearDown() {}

/**
 * @tc.name: Dump_001
 * @tc.desc: Verify Dump with empty args returns true and shows help.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_001, TestSize.Level1)
{
    std::vector<std::string> args;
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_NE(std::string::npos, result.find("Usage"));
}

/**
 * @tc.name: Dump_002
 * @tc.desc: Verify Dump with more than one arg returns true and shows illegal info.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_002, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("--startDump");
    args.push_back("extra");
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_NE(std::string::npos, result.find("unknown command"));
}

/**
 * @tc.name: Dump_003
 * @tc.desc: Verify Dump with args exceeding max size returns false.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_003, TestSize.Level1)
{
    std::vector<std::string> args;
    for (int i = 0; i < hidumper_.DUMP_MAX_SIZE + 1; i++) {
        args.push_back("arg");
    }
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: Dump_004
 * @tc.desc: Verify Dump with single -h arg returns true and shows help.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_004, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("-h");
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_NE(std::string::npos, result.find("Usage"));
    EXPECT_NE(std::string::npos, result.find("show help"));
}

/**
 * @tc.name: Dump_005
 * @tc.desc: Verify Dump with single --startDump arg returns true.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_005, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("--startDump");
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_EQ(true, hidumper_.QueryDumpDataFlag());
    hidumper_.dumpAudioDataFlag_ = false;
}

/**
 * @tc.name: Dump_006
 * @tc.desc: Verify Dump with single --stopDump arg returns true.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_006, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("--stopDump");
    std::string result;
    hidumper_.dumpAudioDataFlag_ = true;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_EQ(false, hidumper_.QueryDumpDataFlag());
}

/**
 * @tc.name: Dump_007
 * @tc.desc: Verify Dump with unknown single arg returns false.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_007, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("--unknownCmd");
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_NE(std::string::npos, result.find("unknown command"));
}

/**
 * @tc.name: Dump_008
 * @tc.desc: Verify Dump with empty string arg.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_008, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("");
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
}

/**
 * @tc.name: ProcessDump_001
 * @tc.desc: Verify ProcessDump with -h arg shows help.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ProcessDump_001, TestSize.Level1)
{
    std::string result;
    int32_t ret = hidumper_.ProcessDump("-h", result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_NE(std::string::npos, result.find("Usage"));
}

/**
 * @tc.name: ProcessDump_002
 * @tc.desc: Verify ProcessDump with --startDump starts dump.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ProcessDump_002, TestSize.Level1)
{
    std::string result;
    int32_t ret = hidumper_.ProcessDump("--startDump", result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_EQ(true, hidumper_.QueryDumpDataFlag());
    hidumper_.dumpAudioDataFlag_ = false;
}

/**
 * @tc.name: ProcessDump_003
 * @tc.desc: Verify ProcessDump with --stopDump stops dump.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ProcessDump_003, TestSize.Level1)
{
    std::string result;
    hidumper_.dumpAudioDataFlag_ = true;
    int32_t ret = hidumper_.ProcessDump("--stopDump", result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_EQ(false, hidumper_.QueryDumpDataFlag());
}

/**
 * @tc.name: ProcessDump_004
 * @tc.desc: Verify ProcessDump with unknown arg shows illegal info.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ProcessDump_004, TestSize.Level1)
{
    std::string result;
    int32_t ret = hidumper_.ProcessDump("--invalid", result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_NE(std::string::npos, result.find("unknown command"));
}

/**
 * @tc.name: ProcessDump_005
 * @tc.desc: Verify ProcessDump with empty string.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ProcessDump_005, TestSize.Level1)
{
    std::string result;
    int32_t ret = hidumper_.ProcessDump("", result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_NE(std::string::npos, result.find("unknown command"));
}

/**
 * @tc.name: StartDumpData_001
 * @tc.desc: Verify StartDumpData sets flag to true.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, StartDumpData_001, TestSize.Level1)
{
    std::string result;
    int32_t ret = hidumper_.StartDumpData(result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_EQ(true, hidumper_.QueryDumpDataFlag());
    EXPECT_NE(std::string::npos, result.find("start dump"));
    hidumper_.dumpAudioDataFlag_ = false;
}

/**
 * @tc.name: StopDumpData_001
 * @tc.desc: Verify StopDumpData sets flag to false.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, StopDumpData_001, TestSize.Level1)
{
    std::string result;
    hidumper_.dumpAudioDataFlag_ = true;
    int32_t ret = hidumper_.StopDumpData(result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_EQ(false, hidumper_.QueryDumpDataFlag());
    EXPECT_NE(std::string::npos, result.find("stop dump"));
}

/**
 * @tc.name: QueryDumpDataFlag_001
 * @tc.desc: Verify QueryDumpDataFlag returns false by default.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, QueryDumpDataFlag_001, TestSize.Level1)
{
    hidumper_.dumpAudioDataFlag_ = false;
    bool ret = hidumper_.QueryDumpDataFlag();
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: QueryDumpDataFlag_002
 * @tc.desc: Verify QueryDumpDataFlag returns true after StartDumpData.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, QueryDumpDataFlag_002, TestSize.Level1)
{
    std::string result;
    hidumper_.StartDumpData(result);
    bool ret = hidumper_.QueryDumpDataFlag();
    EXPECT_EQ(true, ret);
    hidumper_.dumpAudioDataFlag_ = false;
}

/**
 * @tc.name: QueryDumpDataFlag_003
 * @tc.desc: Verify QueryDumpDataFlag returns false after StopDumpData.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, QueryDumpDataFlag_003, TestSize.Level1)
{
    std::string result;
    hidumper_.dumpAudioDataFlag_ = true;
    hidumper_.StopDumpData(result);
    bool ret = hidumper_.QueryDumpDataFlag();
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: ShowHelp_001
 * @tc.desc: Verify ShowHelp appends usage text to result.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ShowHelp_001, TestSize.Level1)
{
    std::string result;
    hidumper_.ShowHelp(result);
    EXPECT_NE(std::string::npos, result.find("Usage"));
    EXPECT_NE(std::string::npos, result.find("-h"));
    EXPECT_NE(std::string::npos, result.find("--startDump"));
    EXPECT_NE(std::string::npos, result.find("--stopDump"));
}

/**
 * @tc.name: ShowIllegalInfomation_001
 * @tc.desc: Verify ShowIllegalInfomation appends unknown command text.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, ShowIllegalInfomation_001, TestSize.Level1)
{
    std::string result;
    int32_t ret = hidumper_.ShowIllegalInfomation(result);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_NE(std::string::npos, result.find("unknown command"));
    EXPECT_NE(std::string::npos, result.find("-h for help"));
}

/**
 * @tc.name: Dump_009
 * @tc.desc: Verify Dump with exactly DUMP_MAX_SIZE args returns true.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_009, TestSize.Level1)
{
    std::vector<std::string> args;
    for (int i = 0; i < hidumper_.DUMP_MAX_SIZE; i++) {
        args.push_back("-h");
    }
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
}

/**
 * @tc.name: Dump_010
 * @tc.desc: Verify Dump start then stop sequence.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_010, TestSize.Level1)
{
    std::vector<std::string> startArgs;
    startArgs.push_back("--startDump");
    std::string startResult;
    bool startRet = hidumper_.Dump(startArgs, startResult);
    EXPECT_EQ(true, startRet);
    EXPECT_EQ(true, hidumper_.QueryDumpDataFlag());

    std::vector<std::string> stopArgs;
    stopArgs.push_back("--stopDump");
    std::string stopResult;
    bool stopRet = hidumper_.Dump(stopArgs, stopResult);
    EXPECT_EQ(true, stopRet);
    EXPECT_EQ(false, hidumper_.QueryDumpDataFlag());
}

/**
 * @tc.name: Dump_011
 * @tc.desc: Verify Dump result is cleared at start.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_011, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back("--startDump");
    std::string result = "previous_content";
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
    EXPECT_EQ(std::string::npos, result.find("previous_content"));
    hidumper_.dumpAudioDataFlag_ = false;
}
/**
 * @tc.name: Dump_012
 * @tc.desc: Verify Dump with null-like single space arg.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_012, TestSize.Level1)
{
    std::vector<std::string> args;
    args.push_back(" ");
    std::string result;
    bool ret = hidumper_.Dump(args, result);
    EXPECT_EQ(true, ret);
}

/**
 * @tc.name: Dump_013
 * @tc.desc: Verify multiple Dump cycles of start and stop.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DaudioSinkHidumperTest, Dump_013, TestSize.Level1)
{
    for (int i = 0; i < 3; i++) {
        std::vector<std::string> startArgs;
        startArgs.push_back("--startDump");
        std::string startResult;
        EXPECT_EQ(true, hidumper_.Dump(startArgs, startResult));
        EXPECT_EQ(true, hidumper_.QueryDumpDataFlag());

        std::vector<std::string> stopArgs;
        stopArgs.push_back("--stopDump");
        std::string stopResult;
        EXPECT_EQ(true, hidumper_.Dump(stopArgs, stopResult));
        EXPECT_EQ(false, hidumper_.QueryDumpDataFlag());
    }
}
} // namespace DistributedHardware
} // namespace OHOS
