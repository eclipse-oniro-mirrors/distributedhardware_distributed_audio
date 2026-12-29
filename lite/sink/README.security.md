# Lite microphone access control

`OPEN_MIC` is a request, not an authorization. Capture is denied by default.
The Sink resolves the peer from the live SoftBus control session and resolves
its device identity through the framework utility. JSON fields, pairing alone,
and a nonempty NetworkId cannot grant microphone access.

The trusted local product/framework integration must register an
`IAccessListener` through `SetAccessListener(listener, timeout, package)` before
capture. The supported timeout is 1–10 seconds. The listener receives a new
request ID, the peer, and `DHType::AUDIO`; it must obtain the product's microphone
access decision and return it through `SetAuthorizationResult(requestId, granted)`.
Only an outstanding matching request accepts one result. Missing listeners,
identity failures, denial, exceptions, timeout and disconnected/replaced sessions
deny capture. No development allowlist or automatic approval is provided.

The Lite framework's `sptr` compatibility implementation is non-owning: the local
integration must retain the listener for the full registration and callback
lifetime. Remove it before destroying it. Listener removal invalidates pending
requests; use `StopDistributedHardware` to stop an already authorized capture.
Results are consumed per start request, not cached as persistent device grants.

The registration/result methods are in-process framework interfaces, not network
commands. Any future IPC bridge must authenticate and authorize its local caller.
`RegisterPrivacyResources` alone is not a grant. A product without a trusted
listener will reject recording; this intentional compatibility change must be
integrated before deployment. The library does not implement a grant UI/service.

Only the current control session may open or close its capture. Reconnecting
creates a new generation; late decisions cannot authorize that new session.
Control events are bounded by entry count and bytes, with duplicate coalescing,
reserved terminal capacity, and an allocation-free stop fallback on saturation.

Host regression (Linux, GCC with C++17):

```sh
DH_FWK_ROOT=/path/to/distributed_hardware_fwk sh lite/sink/test/host/run.sh
```

The test executes the production policy/controller/transport/parser. Hardware
capture and the underlying SoftBus C API are replaced. It verifies denial before
hardware access, explicit grants, three start/stop cycles, session isolation,
late-grant rejection, and queue bounds. It does not prove physical SR-6/SR-7,
audio content, a product authorization UI, or the SoftBus authentication layer.
