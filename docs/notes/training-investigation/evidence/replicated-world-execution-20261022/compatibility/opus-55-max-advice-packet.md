# Advisory request: make a correct dual-GPU candidate meaningfully faster

User explicitly asks for Opus 5.5 Max advice. Give an independent technical critique and prioritize the next discriminating investigation/change. No implementation requested in this consult. Distinguish evidence from hypotheses. Do not recommend weakening the fixed acceptance, precision/objective changes, benchmark resampling or claiming a win from profiled timings. About 900–1400 words maximum, preferably fewer. State if current evidence cannot identify a cause.

## Product and authorized scope
Native C++ Spirula Gaussian-splatting trainer, Vulkan/Slang. Two RTX 3060 12GB, Windows. A bounded native NVIDIA Vulkan campaign is explicitly authorized; no CUDA work. Implementing replicated-world image-parallel training, not camera-parallel. Root alone owns original optimizer/state, Worker contributes pixel-window gradients. Original checkpoint step10000, horizon30000, 1M active/cap splats, original active PPISP and RGB bilagrid, SH stored15 coefficients, native SH value16/SH moments8/nonSH moments16, fused RGB/SH forward. Preserve all native normalization, loss, moments, mean-map handling and checkpoint semantics. Fixed input847, 2880x2880, Root owns rows[0,1472), Worker[1472,2880), halo33, SSIM scales2, blur tolerance3. F16 staging is known; actual final loss prediction/GT formats are NOT established by staging alone.

## Working implementation and evidence
- Wire16/schema2. Real VK_EXT_external_memory_host imports use FOREIGN_EXT ownership across distinct physical-device UUIDs. Only committed Windows shared-memory prefixes are borrowed; GPU drain/unimport precedes growth/unmap. Header/CPU collectives excluded from GPU ownership ranges. No application-side fake peer transfer.
- Root publishes full native read-only snapshot (~172,969,856 input bytes). Worker native full forward/VJP on its window, produces compact canonical gradients (~129–136MB live payload, varying visibility), plus auxiliaries. Root has canonical destination of236,000,000B. Both import425,459,712B committed shared-host ranges, memory flags14. Removed large CPU IPC payload copies, not PCIe traffic.
- Receiver validates IDs on GPU in a mandatory prepass (bounds and strict increasing order), 2 flag words, then six original field scatters. Invalid IDs suppress every scatter; nonfinite words flagged before storage. Bits including minus zero preserved. Production CPU full gradient scan removed; independent audit/cold diagnostics retain it as needed. No extra production readback/wait/submit beyond original refusal fence; no unsafe writes before ID validation.
- Root preserves six original native float additions, auxiliary merge, finite/refusal checks, then original NativeExternal update. Root Capture produces local canonical gradient; External consumes merged canonical gradient without replaying image VJP. Root combined FPBO capture+external is not a separately measured Capture time.
- PPISP v1 group-uniform empty owned-row footprint rejection before 2700-value shared preload/barriers. Full-frame and patched paths unchanged. Valid pixel arithmetic, atomics and precision unchanged.
- Latest source additionally fixes GpuClock default-off semantics: existing profiler enabled flag controls timestamp start/stop events; off retains unconditional non-timing copied event record+sync at prior completion points. Timing-only begin flush omitted off. Off markers explicitly GPU durations -1, gpu_clock_profiled=false; on actual nonnegative GPU durations. No wire/layout change. Automatic bilagrid tuner events remain native and unchanged.
- Latest build passed101 full qualification updates, 5 checkpoints, 8 native CPU config proofs, 4 Python state/sampling inspections. Includes actual ordinary CLI save3 updates, real resume4 updates. Known answers, both-device codec/receiver refusal cases, native gradient consumers, Rows/Camera regressions, finite/refusal/topology/lifecycle cases. Protected original source/config unchanged, no source mutations during native runs. Fresh enabled profile4x32 accepted, all GPU coverage counters submitted=timed with no missing/invalid/pending/unsubmitted. Qualification is not a long-horizon quality claim.

## Fixed real unprofiled acceptance: FAILED, no winner
Completed six source-restored arms in order N/C, C/N, N/C.32 updates each, warm8, early9–20, late21–32. CPU completion drains at8,20,32; continuous24 elapsed is estimator (not sum of windows), /24 for mean update. Six CP10032 and seven native CPU config proofs after entire packet. Every native run exit0, protected source unchanged. Evaluation errors ONLY the three speed misses. All96 Candidate per-update clock records explicitly profiling off, both GPU ms=-1; GPU costs unknown, not zero. SS_PROFILE and legacy SSPLAT_PROFILE absent. PPISP reduction staged, bilagrid backward auto unchanged for both controls/candidates.

Pair1: N24=5.1845210s, C24=6.4487760s; means216.021708/268.699000ms; improvement -24.385184%. Early N/C2.7723275/3.3516280s; late2.4121925/3.0971476s.
Pair2: N24=5.6225295s, C24=6.4383059s; means234.272062/268.262746ms; improvement -14.509064%. Early2.7395470/3.3537266s; late2.8829813/3.0845790s.
Pair3: N24=5.5306844s, C24=6.2043863s; means230.445183/258.516096ms; improvement -12.181167%. Early2.7727078/3.1981017s; late2.7579757/3.0062844s.
Gate remains >=5% improvement in EVERY pair AND EVERY Candidate late12 strictly faster. No averaging/resampling. No rerun to erase this result.
Candidate CPU means ms/update E/L by pair:
P1 mapping13.832/13.804, join21.303/20.517, Root collective10.095/13.353, Worker collective24.288/23.787, whole278.432/257.122.
P2 mapping13.771/13.794, join21.653/20.544, Root collective10.557/13.354, Worker collective23.715/19.313, whole278.526/256.207.
P3 mapping13.796/13.820, join20.852/20.472, Root collective10.317/14.319, Worker collective27.014/19.487, whole265.476/249.582.
Root join starts AFTER local GPU completion (no pending local tail), includes join_wait. NativeExternal is outside join. Root/Worker phases overlap; do not sum them into wall time.

## Latest enabled profile: attribution ONLY, not unprofiled speed
Root arrays explicitly root_cumulative, subtract adjacent boundaries for12-update E/L windows; Worker only cumulative whole32, late unknown_not_zero. Each Root window has24 calls of EACH of fused_ssim.ssim_bt_blur / ssim_bt_blur_adj / ssim_bt_bwd / ssim_reduce. Worker whole32 has64 calls of each. PPISP Root G(grid)14 early/12late; C(rgb)12 perwindow; Worker32 each.
GPU ms per12 window, B/A/S/R/G/C:
N1E21.825/23.782/525.470/.164/446.744/70.765
N1L18.029/20.929/434.895/.151/277.768/64.735
C1E19.309/19.791/460.046/.255/421.332/69.084
C1L19.358/19.850/461.138/.260/271.740/69.170
C2E19.365/19.844/461.456/.258/422.753/69.290
C2L19.334/19.804/460.579/.260/271.177/69.151
N2E21.381/23.471/516.037/.167/445.723/76.142
N2L17.927/20.827/433.076/.148/562.734/147.856
Worker C1 WHOLE32 B/A/S/R/G/C21.248/25.778/511.208/.372/395.033/72.371; C2 21.278/25.863/513.916/.377/396.288/72.455.
Names are generic, NOT tile-qualified or dtype-qualified; actual pipeline specialization and auto selected tile remain unknown. Root SSIM main is ~38.4ms/update, Worker whole ~16ms/update. This is an observation, not proof of full-frame Root work, dtype mismatch, clocks, spill or hardware asymmetry.
Earlier source-bound receiver/grid optimization reduced Root join ~39ms→21ms, ~18ms saving. Now valid speed still misses by28–53ms/update, plus >=5% needed.

## Bounded source investigation facts
SSIM/loss:
- Root and Worker both set backend thread-local loss context inline. Root context installed by inline EngineForward hook; native forward→backward→loss synchronous. Worker sets immediately before synchronous native training. Root clears at world join AFTER loss, Worker clears after native completion. No success-path early clear/handoff found. Two intervening functions _engine_step_image_stages and engine_diagnostic_stage not yet expanded, so not exhaustive proof.
- Backend absent full_height disables window. Otherwise computes dyadic work/owned spans from window, preserving global tile anchoring. Scale0 Root owned[0,1472)/work[0,1505), B owned[1472,2880)/work[1439,2880). Scale1 Root owned[0,736)/work[0,752), B owned[736,1440)/work[720,1440).
- SSIM launcher T24 iff LOCAL Vulkan caps.max_shared_memory>=47712, else16. Dispatch ceil(W/T)*(ceil(end/T)-floor(begin/T))*B from globally anchored floor(begin/T)*T. Scale0 tile rows Root/B63/61(T24),95/91(T16); scale1 32/30 or47/45. No zero-start full-frame special case in examined code.
- Specializations {T,fmts}, fmts=actual render format|(actual GT format<<2). Actual render engine.fwd.rgb_fmt, GT engine.gt.rgb. Generic entry ssim_bt_bwd hides these variants. Captured fusion/raw-F16 presence is enforced equal by accepted Worker checks but does NOT alone prove final SSIM formats match. Actual caps/T/fmts are NOT exposed by current cut receipts.
- Blur-tolerant kernel two moment passes/radius5 stencils, raw gradients owned-only, blurred cotangents work-window because adjoint blur needs overlap. Downsample bounded/even aligned. Both roles do some inactive padding/halo work, no large proven asymmetry. Safe possible adjoint-blur rejection of entire halo-only16row groups is only a few percent of ~1.6ms/update adjoint, far too small alone. Do not call it meaningful fix.
PPISP:
- Auto v1 tiles2,3,4,5,6,8 map M176,120,88,72,56,40, dispatch (2M,2M,8N). 64threads8x8; q=8*bid.y+j; yi=q/M, yf=q%M. M multiple8 so group belongs ONE gridY cell.
- Existing S18 skip rejects all-eight-Y-lane subdivided-range-empty groups. Root rejects63.1/58.3/53.4/53.5/48.2/47.5% by arm; Worker63.9/59.2/54.5/54.2/49.1/48.8%. Includes native partition tail emptiness, not strip savings alone. Surviving pixel loops already clip owned rows before transforms.
- Surviving groups preload300cells*9=2700 floats, nine64thread reductions including zero lanes. No proven safe large local saving. Tightening preload needs corner-index/clamp proof. Actual auto tile UNKNOWN: sampled-arm log can precede RGB override, so arm alone not proof. v2arm6 optin not used by auto0–5.
- No established VRAM eviction/spill, actual clock/power asymmetry, loss-format mismatch, full-frame Root SSIM dispatch, duplicate image VJP or 975-camera kernel dispatch. Do not assert any.

## Ask
1. What are the strongest explanations consistent with ALL facts, ranked but not asserted? Is the near-full Root SSIM cost despite bounded ~half rows the most valuable clue, or are we overfocusing on it?
2. Give the SMALLEST concrete discriminating next evidence packet (actual runtime values, scope, minimally perturbing diagnostics). No broad exploratory campaign, repeated acceptance to find favorable results, numerical changes, or incidental tiny optimization. Distinguish standalone diagnostic instrumentation from acceptance builds.
3. Identify at most two substantial implementation directions IF supported by that evidence. Is a workload partition change useful/legitimate only after proving workload rates and preserving exact native global objective? Fixed acceptance/cut constraints must not be silently revised.
4. State what would falsify each direction and when to stop polishing this transport architecture instead of celebrating correct-but-slower execution. We still need a meaningful solution, not a fake completion.
