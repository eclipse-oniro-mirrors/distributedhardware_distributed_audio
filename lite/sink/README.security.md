# Lite microphone access control

The complete default authorization path is provided by this repository. It does
not require an external framework listener, UI service, SoftBus patch, or changes
to multimedia_audio_lite. No device is approved automatically.
Pairing establishes peer identity; it does not authorize microphone capture.

## Local administrator authorization

Build `lite/sink:distributed_audio_sink_sdk` and `lite/sink:daudio_mic_accessctl`.
On L1, a local root administrator explicitly grants microphone start attempts:

```sh
daudio_mic_accessctl grant <L2-device-UDID> 60 1
daudio_mic_accessctl revoke <L2-device-UDID>
```

The numeric arguments are the validity window in seconds (1–300) and the maximum
number of start attempts (1–16). Confirm the stable device UDID from trusted
device information; it is not the HDC serial number or an ID supplied in a control
message. Grants are specific to this microphone resource and one device, not
wildcards or application-wide permission grants.

The store lives at `/dev/daudio-mic-grants` in RAM. Its parent must be root-owned
and not group/world-writable; the grant directory must be root-owned mode 0700,
and regular, single-link grant files must be root-owned mode 0600. Symlinks and
invalid records fail closed. The library and CLI serialize updates using a
nonblocking file lock and atomically replace records. Each grant is consumed
before capture, including an attempt whose later hardware setup fails.
Expiry prevents new starts; it does not stop a recording already authorized.
Revocation cancels unused attempts. Use the normal stop control for an active
recording. Grants expire, are exhausted by consumption, and disappear on reboot.
Root is the local permission authority; ordinary apps and network packets cannot
create or renew grants. The current L1 framework runs with UID 0. Other products
must review the local authority model rather than relax these checks.

The Sink obtains the peer from the live SoftBus session, resolves its stable
identity via the framework utility, checks/consumes the corresponding grant, and
revalidates the session before hardware start. JSON device IDs and pairing alone
are not grants. The same HAP can test denial with no grant, then positive capture
after an explicit local grant, with networking otherwise unchanged.

## Optional framework authorization callback

Products may instead register a trusted in-process `IAccessListener` through
`SetAccessListener(listener, timeout, package)` (timeout 1–10 seconds), and provide
one result via `SetAuthorizationResult(requestId, granted)`. If registered, this
provider takes precedence: a rejection/error/timeout never falls back to local
grants. Decisions are bound to outstanding locally generated requests, real peer
identity, and the live session. Late, duplicate, or mismatched results fail.
The Lite `sptr` shim is non-owning; the caller must retain its listener until it
has been removed and all callbacks finish. A future IPC bridge must authorize
its local caller. `RegisterPrivacyResources` by itself grants no microphone use.

## Session and queue isolation

Only the current control session can open/close its capture. Reconnect creates a
new generation. Control events are bounded by count and bytes, coalesced, and
reserve terminal-event capacity with an allocation-free stop fallback.

## Tests

Run the host regression in an isolated Linux root test environment:

```sh
DH_FWK_ROOT=/path/to/distributed_hardware_fwk sh lite/sink/test/host/run.sh
```

The test uses the real grant store and production policy/controller/transport/
parser, including explicit administrator grants with no listener, denial before
hardware access, expiry, exhaustion, revocation, non-root rejection, permissions,
symlinks, concurrent consumption, and three authorized start/stop cycles. Only
the capture hardware and underlying SoftBus C APIs are substituted. It does not
prove physical SR-6/SR-7, audio quality, or the SoftBus authentication layer.
