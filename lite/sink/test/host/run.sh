#!/bin/sh
# Copyright (c) 2026 Huawei Device Co., Ltd.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

set -eu
base=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
: "${DH_FWK_ROOT:?Set DH_FWK_ROOT to the framework repository}"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror -pthread -I"$base/test/host/include" \
  -I"$base/include" -I"$base/src/transport" -I"$base/src/protocol" -I"$base/src/queue" \
  -isystem "$DH_FWK_ROOT/lite/common/utils/include" \
  "$base/test/host/security_regression_test.cpp" "$base/src/microphone_access_policy.cpp" \
  "$base/src/microphone_grant_store.cpp" "$base/src/audio_sink_controller.cpp" "$base/src/transport/softbus_transport.cpp" \
  "$base/src/transport/control_listener.cpp" "$base/src/protocol/wire_encoder.cpp" \
  "$base/src/queue/bounded_frame_queue.cpp" -o "$out/security-regression"
timeout 30 "$out/security-regression"

g++ -std=c++17 -Wall -Wextra -Werror -pthread -I"$base/include" \
  "$base/test/host/persistent_consent_test.cpp" "$base/src/microphone_grant_store.cpp" \
  -o "$out/persistent-consent-test"
timeout 30 "$out/persistent-consent-test"
