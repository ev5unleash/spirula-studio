# Gate 0 evidence — completed 2026-10-21

Worktree: <HOST_PATH>
Branch: continue/nvidia-vulkan-strip-proof
Base: 9c56cfb9cf7f69cce5c84699149b707e0340b645
User checkout untouched; no commit/push/PR. NVIDIA Vulkan only; CUDA forbidden.

## Disposition

No observed current-executor headroom; qualification inconclusive. Completion-aligned native/strip ms per update:210.032375/261.97675 for9–20;189.4631916667/227.9191666667 for21–32. Strip slower24.73%/20.30%. Continuous9–32 native4.7939483s,strip5.8787514s. Both blocks evolved, one pair only, no repeat/counterbalance. Desktop interference was explicitly authorized; actual pre-arm utilization0%, thermal state unmatched. No clean performance/quality/32-update equivalence/ordinary-sampler/recovery claim.

## Evidence

- execution-packet.md: original scope, resource/timing policy and bounded budget.
- interference-approval.json: explicit user authorization after failed eligibility.
- preflight.json: source/config/model/JPEG checks, device/host/topology/storage records.
- build.log/build-exit.txt: launcher quoting failure before build started.
- build-final.log/build-final-exit.txt: one actual Vulkan dev build, exit0.
- build-identity.json, CMakeCache.txt, tools/: exact source/executable hashes and retained binaries.
- g1_native_proof.executed.cpp: exact executed source; SHA matches build identity.
- smoke.log, smoke-exit.txt, smoke/: passing buffer smoke with three negative publication cases; no training.
- native-ineligible-before.json: original37/37/36% authority samples; no trainer launched.
- native/strip-launch.json: commands and cleared SS_/SSPLAT_ environment (staged PPISP only).
- native/strip-before.json, native/strip-after.json, *-interference-policy.json: telemetry and process observations.
- native.log/strip.log and native-exit.txt/strip-exit.txt: exactly one actual source run per arm, both exit0.
- native-32/image-strip-source-run.jsonl and strip-32/image-strip-source-run.jsonl: full32updates, scope, block timing and accepted results.
- native-32/session/step-000010032.ckpt and strip-32/session/step-000010032.ckpt: full retained endpoints, not replacement sources.
- gate0-assessment.json: validated records, finite losses, endpoints, block arithmetic and limitations.
- execution-plan-with-result.md: public path-free disposition snapshot.
- executed-*.txt: exact execution/preflight/assessment scripts; runnable throwaway copies removed after use.

The initial assessment incorrectly compared decoded UINT8 RGB to the historical prepared FLOAT32 GT hash and failed that assertion; no rerun occurred. Both arms decoded identical24883200-byte UINT8 RGB with SHA8a588ea44d007652ca5f92ce8a5f2d0c62f78544e8f903505b06ca488abd92bf. Historical99532800-byte prepared FLOAT32 hash103e1ba5a26ff00eae15c832873f390a281cc3780b19f4c6fdf4edc570667e2a was not remeasured. Source/config, encoded JPEG and COLMAP identities matched retained records.

No trainers remained at assessment; C free106121187328bytes. Originals and all failed evidence retained. No later gate launched. Next proposed approval: bounded Gate2a causal investigation using retained evidence first; no automatic repeat, profile, fusion, packing or longer campaign.
