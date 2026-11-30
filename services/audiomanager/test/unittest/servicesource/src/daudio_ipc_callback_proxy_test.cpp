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

#include "daudio_ipc_callback_proxy_test.h"

#include "daudio_ipc_callback_proxy.h"
#include "daudio_errorcode.h"
#include "daudio_log.h"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DAudioIpcCallbackProxyTest::SetUpTestCase(void) {}

void DAudioIpcCallbackProxyTest::TearDownTestCase(void) {}

void DAudioIpcCallbackProxyTest::SetUp()
{
    remoteObject_ = new TestIpcCallbackStub();
}

void DAudioIpcCallbackProxyTest::TearDown()
{
    remoteObject_ = nullptr;
}

/**
 * @tc.name: OnNotifyRegResult_001
 * @tc.desc: Verify the OnNotifyRegResult function with normal parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyRegResult_001, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "test_dev_001";
    std::string dhId = "1";
    std::string reqId = "req_001";
    int32_t status = 0;
    std::string resultData = "success";
    int32_t ret = proxy->OnNotifyRegResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyRegResult_002
 * @tc.desc: Verify the OnNotifyRegResult function with empty parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyRegResult_002, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "";
    std::string dhId = "";
    std::string reqId = "";
    int32_t status = -1;
    std::string resultData = "";
    int32_t ret = proxy->OnNotifyRegResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyRegResult_003
 * @tc.desc: Verify the OnNotifyRegResult function with long parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyRegResult_003, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId(256, 'a');
    std::string dhId(128, 'b');
    std::string reqId(128, 'c');
    int32_t status = 100;
    std::string resultData(1024, 'd');
    int32_t ret = proxy->OnNotifyRegResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyRegResult_004
 * @tc.desc: Verify the OnNotifyRegResult function with special characters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyRegResult_004, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "dev@#$%^&*";
    std::string dhId = "dhId_123";
    std::string reqId = "req!@#";
    int32_t status = 200;
    std::string resultData = "{\"key\":\"value\"}";
    int32_t ret = proxy->OnNotifyRegResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyUnregResult_001
 * @tc.desc: Verify the OnNotifyUnregResult function with normal parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyUnregResult_001, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "test_dev_002";
    std::string dhId = "2";
    std::string reqId = "req_002";
    int32_t status = 0;
    std::string resultData = "unregister success";
    int32_t ret = proxy->OnNotifyUnregResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyUnregResult_002
 * @tc.desc: Verify the OnNotifyUnregResult function with empty parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyUnregResult_002, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "";
    std::string dhId = "";
    std::string reqId = "";
    int32_t status = 0;
    std::string resultData = "";
    int32_t ret = proxy->OnNotifyUnregResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyUnregResult_003
 * @tc.desc: Verify the OnNotifyUnregResult function with long parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyUnregResult_003, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId(512, 'x');
    std::string dhId(64, 'y');
    std::string reqId(64, 'z');
    int32_t status = -99;
    std::string resultData(2048, 'w');
    int32_t ret = proxy->OnNotifyUnregResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyUnregResult_004
 * @tc.desc: Verify the OnNotifyUnregResult function with json result data.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyUnregResult_004, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "devId_json";
    std::string dhId = "134217729";
    std::string reqId = "req_json";
    int32_t status = 1;
    std::string resultData = "{\"result\":\"ok\",\"code\":0}";
    int32_t ret = proxy->OnNotifyUnregResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnHardwareStateChanged_001
 * @tc.desc: Verify the OnHardwareStateChanged function with normal parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnHardwareStateChanged_001, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "dev_state_001";
    std::string dhId = "1";
    int32_t status = 1;
    int32_t ret = proxy->OnHardwareStateChanged(devId, dhId, status);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnHardwareStateChanged_002
 * @tc.desc: Verify the OnHardwareStateChanged function with empty parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnHardwareStateChanged_002, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "";
    std::string dhId = "";
    int32_t status = 0;
    int32_t ret = proxy->OnHardwareStateChanged(devId, dhId, status);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnHardwareStateChanged_003
 * @tc.desc: Verify the OnHardwareStateChanged function with various status values.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnHardwareStateChanged_003, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "dev_state_003";
    std::string dhId = "2";
    int32_t ret1 = proxy->OnHardwareStateChanged(devId, dhId, -1);
    EXPECT_EQ(DH_SUCCESS, ret1);
    int32_t ret2 = proxy->OnHardwareStateChanged(devId, dhId, 100);
    EXPECT_EQ(DH_SUCCESS, ret2);
    int32_t ret3 = proxy->OnHardwareStateChanged(devId, dhId, 2147483647);
    EXPECT_EQ(DH_SUCCESS, ret3);
    int32_t ret4 = proxy->OnHardwareStateChanged(devId, dhId, -2147483648);
    EXPECT_EQ(DH_SUCCESS, ret4);
}

/**
 * @tc.name: OnHardwareStateChanged_004
 * @tc.desc: Verify the OnHardwareStateChanged function with long devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnHardwareStateChanged_004, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId(1024, 'd');
    std::string dhId(128, 'h');
    int32_t status = 5;
    int32_t ret = proxy->OnHardwareStateChanged(devId, dhId, status);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnDataSyncTrigger_001
 * @tc.desc: Verify the OnDataSyncTrigger function with normal devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnDataSyncTrigger_001, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "dev_sync_001";
    int32_t ret = proxy->OnDataSyncTrigger(devId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnDataSyncTrigger_002
 * @tc.desc: Verify the OnDataSyncTrigger function with empty devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnDataSyncTrigger_002, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "";
    int32_t ret = proxy->OnDataSyncTrigger(devId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnDataSyncTrigger_003
 * @tc.desc: Verify the OnDataSyncTrigger function with long devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnDataSyncTrigger_003, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId(2048, 's');
    int32_t ret = proxy->OnDataSyncTrigger(devId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnDataSyncTrigger_004
 * @tc.desc: Verify the OnDataSyncTrigger function with special characters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnDataSyncTrigger_004, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "dev@sync#test$";
    int32_t ret = proxy->OnDataSyncTrigger(devId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: ProxyCreation_001
 * @tc.desc: Verify creating proxy with valid remote object.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, ProxyCreation_001, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    EXPECT_NE(nullptr, proxy);
}

/**
 * @tc.name: ProxyCreation_002
 * @tc.desc: Verify creating proxy with different remote objects.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, ProxyCreation_002, TestSize.Level1)
{
    sptr<IRemoteObject> remoteObj1 = new TestIpcCallbackStub();
    sptr<DAudioIpcCallbackProxy> proxy1(new DAudioIpcCallbackProxy(remoteObj1));
    EXPECT_NE(nullptr, proxy1);

    sptr<IRemoteObject> remoteObj2 = new TestIpcCallbackStub();
    sptr<DAudioIpcCallbackProxy> proxy2(new DAudioIpcCallbackProxy(remoteObj2));
    EXPECT_NE(nullptr, proxy2);
    EXPECT_NE(proxy1, proxy2);
}
/**
 * @tc.name: OnNotifyRegResult_005
 * @tc.desc: Verify OnNotifyRegResult with json result data.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyRegResult_005, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "devId_json_reg";
    std::string dhId = "134217729";
    std::string reqId = "req_json_reg";
    int32_t status = 1;
    std::string resultData = "{\"result\":\"ok\",\"code\":0}";
    int32_t ret = proxy->OnNotifyRegResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyRegResult_006
 * @tc.desc: Verify OnNotifyRegResult with negative status.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyRegResult_006, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "devId_neg";
    std::string dhId = "1";
    std::string reqId = "req_neg";
    int32_t status = -99;
    std::string resultData = "error_occurred";
    int32_t ret = proxy->OnNotifyRegResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyUnregResult_005
 * @tc.desc: Verify OnNotifyUnregResult with special characters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnNotifyUnregResult_005, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "dev@#$%^&*";
    std::string dhId = "dhId_456";
    std::string reqId = "req!@#";
    int32_t status = 200;
    std::string resultData = "{\"key\":\"value\"}";
    int32_t ret = proxy->OnNotifyUnregResult(devId, dhId, reqId, status, resultData);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnHardwareStateChanged_005
 * @tc.desc: Verify OnHardwareStateChanged with various dhId values.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnHardwareStateChanged_005, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "devId_dhId_test";
    std::vector<std::string> dhIds = {"1", "134217729", "", "dhId_special@#$"};
    int32_t status = 1;
    for (const auto &dhId : dhIds) {
        int32_t ret = proxy->OnHardwareStateChanged(devId, dhId, status);
        EXPECT_EQ(DH_SUCCESS, ret);
    }
}

/**
 * @tc.name: OnDataSyncTrigger_005
 * @tc.desc: Verify OnDataSyncTrigger with json devId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, OnDataSyncTrigger_005, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    std::string devId = "{\"devId\":\"test\",\"networkId\":\"abc\"}";
    int32_t ret = proxy->OnDataSyncTrigger(devId);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: AllMethodsCombined_001
 * @tc.desc: Verify all proxy methods called in sequence.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, AllMethodsCombined_001, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    int32_t ret1 = proxy->OnNotifyRegResult("dev1", "1", "req1", 0, "data1");
    EXPECT_EQ(DH_SUCCESS, ret1);
    int32_t ret2 = proxy->OnNotifyUnregResult("dev1", "1", "req1", 0, "data1");
    EXPECT_EQ(DH_SUCCESS, ret2);
    int32_t ret3 = proxy->OnHardwareStateChanged("dev1", "1", 1);
    EXPECT_EQ(DH_SUCCESS, ret3);
    int32_t ret4 = proxy->OnDataSyncTrigger("dev1");
    EXPECT_EQ(DH_SUCCESS, ret4);
}

/**
 * @tc.name: ProxyCreation_003
 * @tc.desc: Verify creating proxy and calling methods repeatedly.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioIpcCallbackProxyTest, ProxyCreation_003, TestSize.Level1)
{
    sptr<DAudioIpcCallbackProxy> proxy(new DAudioIpcCallbackProxy(remoteObject_));
    for (int i = 0; i < 10; i++) {
        std::string devId = "dev_" + std::to_string(i);
        int32_t ret = proxy->OnDataSyncTrigger(devId);
        EXPECT_EQ(DH_SUCCESS, ret);
    }
}
} // namespace DistributedHardware
} // namespace OHOS
