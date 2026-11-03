# Approved Gate 0 execution packet

User requested execution in the NVIDIA strip feature worktree. This authorizes Gate 0 only under the plan's per-gate stopping rule. User subsequently selected “Approve runner-only buffer smoke”: one authority NVIDIA Vulkan invocation with no dataset, training or optimizer updates, followed by the approved build and native/strip 32-update arms.

## Scope and sequence

1. Edit only g1_native_proof.cpp for opt-in timing/helper/smoke; preserve existing numerical gates, ordinary trainer and no-flag runner behavior. No engine/runtime/shader changes.
2. One final-source Vulkan headless dev build, patented features off, no CUDA.
3. One synthetic buffer smoke; maximum four asynchronous write/readback rounds, tiny buffers, zero optimizer updates. Same helper as source-run. Verify drained contents and incomplete/faulted timing refuses acceptance. Exact CLI and byte count to be recorded from implementation before execution.
4. Native then strip, one independent full-step10000 restore each, exactly32 updates, full10032 endpoints, unchanged30000 horizon and fixed847 at2880². Staged PPISP, no profile/audits. No extra source arms/retries.
5. Drain at8/20/32 through backend::device_synchronize (all live streams), then backend error check. Strip Complete/phases_complete/output fence/finish precede synchronous progress callback. No new worker acknowledgement protocol. Boundary drain prevents next update submission. Fixed-input replay bypasses ordinary async sampler; no ordinary-sampler coverage claimed.
6. Record blocks9–20/21–32, continuous9–32 including boundary bookkeeping, drain call durations, unchanged legacy host times. Internal async overlap retained. Setup/save outside block windows. Callback serialization policy recorded by implementation.
7. Stop after assessment. No Gate1/2/3/4, fusion, cut sweep, packing or capability campaign.

## Eligibility and confounds

Protected source/config/COLMAP model/fixed JPEG hashes matched previous records. Full-corpus byte identity is not claimed. Prepared input identity will be checked against preserved proof where exposed; do not invent a prepared-input hash if runner does not emit one. Initial C free107541221376 bytes; reserve8GiB planned growth plus10GiB floor.

Two RTX3060s, driver617.14, expected UUIDs in preflight.json. nvidia-smi topology reports PXB; not a Vulkan peer-memory capability result. CPU Ryzen93950X, Balanced power plan, inherited/default process affinity. No power/clock/affinity changes. Desktop/browser remain live; not a dedicated host. Initial authority utilization40% is a confound, not a performance result.

Before each arm take three utilization/clock/power/temperature samples one second apart and inspect trainer/process list. Refuse a competing trainer or sustained utilization above10% across all three samples; do not terminate unrelated jobs. Transient desktop use remains a stated uncertainty. Retain before/after telemetry and GPU process lists. Require both UUIDs and unchanged driver/build. Fixed30second idle gap before each arm, measured after prior operation, same policy. This is conditioning, not proof of thermal equivalence.

## Decision

Two arms diagnose persistence/trends only, not a performance pass or between-run noise. Lower strip blocks are directional; marginal/evolving/interfered results remain unresolved. No window moving, no speedup/steady-state/32-update equivalence/quality/recovery claim. Preserve all failed evidence and full endpoints. No commit, push or PR.
