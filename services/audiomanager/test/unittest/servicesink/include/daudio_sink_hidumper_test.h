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

#ifndef DAUDIO_SINK_HIDUMPER_TEST_H
#define DAUDIO_SINK_HIDUMPER_TEST_H

#include <gtest/gtest.h>

#define private public
#include "daudio_sink_hidumper.h"
#undef private

namespace OHOS {
namespace DistributedHardware {
class DaudioSinkHidumperTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    DaudioSinkHidumper &hidumper_ = DaudioSinkHidumper::GetInstance();
};
} // namespace DistributedHardware
} // namespace OHOS
#endif // DAUDIO_SINK_HIDUMPER_TEST_H
