#!/bin/sh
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
