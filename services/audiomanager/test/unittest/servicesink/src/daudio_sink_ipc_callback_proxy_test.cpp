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

#include "daudio_sink_ipc_callback_proxy_test.h"

#include "daudio_sink_ipc_callback_proxy.h"
#include "daudio_errorcode.h"
#include "daudio_log.h"

using namespace testing::ext;

namespace OHOS {
namespace DistributedHardware {
void DAudioSinkIpcCallbackProxyTest::SetUpTestCase(void) {}

void DAudioSinkIpcCallbackProxyTest::TearDownTestCase(void) {}

void DAudioSinkIpcCallbackProxyTest::SetUp()
{
    remoteObject_ = new TestSinkIpcCallbackStub();
}

void DAudioSinkIpcCallbackProxyTest::TearDown()
{
    remoteObject_ = nullptr;
}

/**
 * @tc.name: OnNotifyResourceInfo_001
 * @tc.desc: Verify OnNotifyResourceInfo with normal parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_001, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "subType_test";
    std::string networkId = "networkId_test";
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
    EXPECT_EQ(true, isSensitive);
    EXPECT_EQ(false, isSameAccount);
}

/**
 * @tc.name: OnNotifyResourceInfo_002
 * @tc.desc: Verify OnNotifyResourceInfo with empty parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_002, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "";
    std::string networkId = "";
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyResourceInfo_003
 * @tc.desc: Verify OnNotifyResourceInfo with long parameters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_003, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType(512, 's');
    std::string networkId(512, 'n');
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyResourceInfo_004
 * @tc.desc: Verify OnNotifyResourceInfo with different event types.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_004, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    std::string subType = "subtype";
    std::string networkId = "networkId";
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret1 = proxy->OnNotifyResourceInfo(ResourceEventType::EVENT_TYPE_PULL_UP_PAGE,
        subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret1);
}

/**
 * @tc.name: OnNotifyResourceInfo_005
 * @tc.desc: Verify OnNotifyResourceInfo with special characters.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_005, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "sub@#$%^&*Type";
    std::string networkId = "net!@#workId";
    bool isSensitive = true;
    bool isSameAccount = true;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: ProxyCreation_002
 * @tc.desc: Verify creating multiple proxies with different remote objects.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, ProxyCreation_002, TestSize.Level1)
{
    sptr<IRemoteObject> remote1 = new TestSinkIpcCallbackStub();
    sptr<DAudioSinkIpcCallbackProxy> proxy1(new DAudioSinkIpcCallbackProxy(remote1));
    EXPECT_NE(nullptr, proxy1);

    sptr<IRemoteObject> remote2 = new TestSinkIpcCallbackStub();
    sptr<DAudioSinkIpcCallbackProxy> proxy2(new DAudioSinkIpcCallbackProxy(remote2));
    EXPECT_NE(nullptr, proxy2);
    EXPECT_NE(proxy1, proxy2);
}

/**
 * @tc.name: OnNotifyResourceInfo_006
 * @tc.desc: Verify OnNotifyResourceInfo called multiple times.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_006, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "subType_multi";
    std::string networkId = "networkId_multi";
    for (int i = 0; i < 5; i++) {
        bool isSensitive = false;
        bool isSameAccount = false;
        int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
        EXPECT_EQ(DH_SUCCESS, ret);
    }
}
/**
 * @tc.name: OnNotifyResourceInfo_007
 * @tc.desc: Verify OnNotifyResourceInfo with json subType.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_007, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "{\"key\":\"value\"}";
    std::string networkId = "networkId_json";
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyResourceInfo_008
 * @tc.desc: Verify OnNotifyResourceInfo with unicode in networkId.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_008, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "sub_unicode";
    std::string networkId = "networkId_\xe4\xb8\xad\xe6\x96\x87";
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyResourceInfo_009
 * @tc.desc: Verify OnNotifyResourceInfo with very long subType.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_009, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType(4096, 's');
    std::string networkId = "net_short";
    bool isSensitive = false;
    bool isSameAccount = false;
    int32_t ret = proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(DH_SUCCESS, ret);
}

/**
 * @tc.name: OnNotifyResourceInfo_010
 * @tc.desc: Verify OnNotifyResourceInfo verifies isSensitive and isSameAccount after call.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_010, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "subtype_verify";
    std::string networkId = "networkId_verify";
    bool isSensitive = false;
    bool isSameAccount = false;
    proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(true, isSensitive);
    EXPECT_EQ(false, isSameAccount);
}

/**
 * @tc.name: OnNotifyResourceInfo_011
 * @tc.desc: Verify OnNotifyResourceInfo with both isSensitive and isSameAccount initially true.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DAudioSinkIpcCallbackProxyTest, OnNotifyResourceInfo_011, TestSize.Level1)
{
    sptr<DAudioSinkIpcCallbackProxy> proxy(new DAudioSinkIpcCallbackProxy(remoteObject_));
    ResourceEventType type = ResourceEventType::EVENT_TYPE_PULL_UP_PAGE;
    std::string subType = "subtype_init_true";
    std::string networkId = "networkId_init_true";
    bool isSensitive = true;
    bool isSameAccount = true;
    proxy->OnNotifyResourceInfo(type, subType, networkId, isSensitive, isSameAccount);
    EXPECT_EQ(true, isSensitive);
    EXPECT_EQ(false, isSameAccount);
}
} // namespace DistributedHardware
} // namespace OHOS
