# Network adapter productization

M2 T37 after [Vista](../history/M2-T36-vista-proposal.md). Keep [S27](../history/M2-T36-vista.md#s27-isolated-ethernet)
as the isolated baseline. No forwarding work in T36.

## Product boundary

Keep the guest PCI identity and native guest drivers stable. Offer
explicit isolated operation and outbound NAT following the Windows
routing table. Preserve isolation without host access until enabled.
Do not expose the host adapter, copy its MAC, create a host bridge,
or accept unsolicited inbound traffic. Assess bridge demand separately.

## Selection ledger

S1 no-device behavior and wait attribution. S2 native driver matrix by edition.
S3 performance model, selection and product boundary. No implementation
until owner review. Retain zero, one and multiple interfaces as design cases.

## Selection for review

[Evidence and design](../history/M2-T37-network.md#s3-selection-and-architecture)
retain RTL8139 and the isolated default. Add explicit hardware omission
and optional routed NAT. Defer multiple bound adapters and legacy NICs
until their resource, compatibility and performance gates are met.

## Approved continuation

S4 supersedes the initial ranking. Select Intel 82557C first. S5 models
SCB, CU/RU, EEPROM, PHY and IRQ. S6 verifies inbox drivers. S7 adds
outbound networking. S8 covers multiple interfaces. S9 measures traffic
and retires RTL8139 only after the replacement passes. Joint acceptance.

## Implementation checks

1. Audit register, reset, filtering, DMA and IRQ behavior, including
   receive wrap, link change, suspend, cancellation and recovery.
2. Separate Ethernet frame exchange from the isolated peer where the
   second backend needs it. Keep host sockets and route selection out
   of Board. Machine orders guest completion and cancels stale work.
3. Implement DHCP, DNS and outbound connectivity for the NAT profile.
   Define link loss, adapter switching, VPN route and reconnect behavior.
   Bound queues, handle backpressure and clean up on reset and exit.
4. Verify native drivers on installed Windows 2000, XP and Vista.
   Preserve offline setup. Check Windows 7 during its own admission.

## Exit

Use authorized endpoints for actual TCP and UDP transfers, name
resolution and route changes. Verify isolation, no inbound listener,
concurrent guests, network loss and recovery. Report throughput, CPU,
latency tails, drops, idle cost, boot, shutdown and handles after reset.
Do not infer external connectivity from local echo. Require affected
Windows delivery, RunOS integration, published preview and eight checks.
