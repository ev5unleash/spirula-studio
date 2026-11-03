# Assignment: joint autonomous multi-GPU execution plan

The user agrees with the last ranked recommendation and asks Fable 5.1 and Astra to work out a plan together. You are independently drafting the same bounded plan; the parent will reconcile, then ask both for reciprocal review. Planning only now: no build/profile/training/implementation is authorized by this planning turn. Return <=1800 words, concrete phase/decision tables. Do not claim future tests or source changes have happened.

## Parent's proposed plan shape (critique specifics, not the goal)

Preserve the closed experimental ledger. Add a new current execution section to docs/notes/multi-gpu-training-execution-plan.md in the existing proper worktree. Finite autonomous graph: preflight/provenance -> existing per-kernel native/row attribution -> select ONE causally supported spatial-work candidate (or automatically bypass if attribution does not support it) -> operator/source/lifecycle gates -> matched end-to-end timing -> qualification if successful; otherwise progress to a bounded, independent-projection/world-gradient design/feasibility gate, with genuine compact-camera transport as a conditional alternate, not an endless tweak queue. The plan must decide exact scope/fallbacks rather than treating an architectural recommendation as proof. Prefer reuse of existing SS_PROFILE and proof tools, no new benchmark framework. Routine gates advance/retire automatically, no asking the user at each phase. Define finite terminal results: qualified candidate, completed negative/inconclusive portfolio, or true external safety/prerequisite blocker. Need a credible minimal numerical/quality acceptance route, not invented post-hoc thresholds. Recommend whether next architectural candidate should actually be built inside this plan or end at feasibility, and WHY.

## Hard constraints

- NVIDIA Vulkan explicitly authorized by the user; CUDA explicitly forbidden. Current hardware: two RTX 3060 12GB devices, Windows. No 3+ device measurements available. Fresh discovery needed before execution; no hardware invention.
- Lower latency of ONE synchronous training job; not independent-job throughput, stale updates, larger batch semantics as a substitute, frozen appearance/topology, independently normalized crops, duplicated shared optimizer or reduced quality.
- Same logical native batch-one objective first; active PPISP, quantized RGB grid/AdaGrad, topology and one authoritative native update. PPISP staged is explicitly selected for all matched arms, not made default.
- Camera-parallel is batch-two and must beat native batch-two before any comparison to batch-one. Schedule/batching lane remains separate, not mandatory rerun here.
- Existing protected full step-10000 source, 1M capacity, original 30000-step horizon, ds-1104 ordering/split and input847 2880x2880. Exact private paths/checksums are already in private evidence; no private paths in public docs. Dataset is now Y:, NOT Z:; old remote shares unavailable. Full endpoints do not replace source.
- Do not modify originals; path relocation needs separate working copy and original/new identities. Checkpoint-local config wins, then run config. Config resolver has been fixed and exercised.
- At least 10 GiB free after planned growth; one process/GPU; inspect foreign jobs, do not terminate them or wait indefinitely. Owned worker failures must refuse checkpoint publication and leave no orphans.
- Proper worktree <HOST_PATH>; existing uncommitted changes must be preserved. No commits/push/PR/default promotion. Use build_develop.bat -DSS_BACKEND=vulkan -DSS_BUILD_GUI=OFF -DSS_ENABLE_PATENTED=OFF; no CUDA, full suite or long campaign automatically. Targeted checks only. No Caddy operations.
- User wants autonomous plausible attempts AND final ranked report; do not add routine approval pauses. Real scope/safety expansion or unreachable external prerequisite may block; record and finish reachable work. Bound count/decision graph, not a wall-clock deadline or retired admission ledger.

## Grounded completed evidence

Current plan public results: docs/notes/multi-gpu-training-execution-plan.md:1050-1203; docs/testing.md:335-481; src/backend/vulkan/README.md:104-139. Worktree contains experimental opt-in implementations. Native default.
- RGB-grid VJP split:68-77% slower than matched native.
- Prepared full-buffer camera parallel:20-30% slower than native batch2.
- Raw native-ingested camera parallel, three restored alternating32-update pairs (8warmup, two12-update drained blocks):13.40%,16.24%,26.86% slower than native batch2.
- Raw native-ingested rows, same protocol versus native batch1:9.87% slower,3.09% faster,7.56% slower. Failed prospective >=5% paired-mean gain in EVERY pair and no late-block reversal. No repeat/cut sweep to chase the favorable pair.
- Row warm median A pixel133.012ms/B82.219ms, input59.18MB/output34.62MB; snapshot7.107ms, authority mapping3.533, worker mapping6.222, wholejoin10.453, joinwait.004. These intervals overlap/dependency-inclusive. NO summing or interpreting byte fractions/timing spread as a hard bound.
- Persistent worker/mappings ALREADY implemented. mapping_ms is CPU memcpy, not repeated OS mapping. No demonstrated external-host-import/peer transport.
- Raw ingestion:10 camera and9 nonempty-row cases PASS (u8/u16/masks/imagecolor/K1warped; camera K2two-face). Both one-update gradient/appearance source proofs, cross-cut regressions, idle/dispatched worker-loss checkpoint refusals PASS.
- Real ordinary CLI STOP/resume both cuts10000->10003->10007 PASS, full state/original horizon/source unchanged/noorphans.
- Four-update row/native/native-repeat diagnostic:24fields/28persistentarrays decoded, unexpectednonfinite0. Active topology, observation cohort960921 NOT stable row identity. Means update-normalized error row.57672/native-repeat.58966 NOT an equivalence gate. No accepted full-update threshold exists; do not invent a post-hoc pass.
- Native b1 quality30000/native b2 sqrt2-LR schedule15000 completed108held-out. Close aggregatePSNR19.17190/19.15260, mixed perview. ONE unpaired stochastic comparison; historical AMD envelopes diagnostic only, not fresh NVIDIA tolerance. Timing interrupted/concurrent, no time-to-quality claim. Avoid an automatic long repeated quality campaign without an explicit bounded design in this plan.
- Final Vulkan devbuildPASS, targeted checkpoint_resolution_test/b1_merge_contract2/2PASS; standaloneCPUcomparisonPASS. No currenttrainer/proofjobs atcloseout; storage49.21GBfree then (must rediscover).

## Source audit qualifying Astra's previous ROI advice (current source evidence)

Do not assume full-shaped buffers mean full-image arithmetic!
- kernels/ImageStrip.cpp:27-58 maps global pyramid height and aligned cut; halo=(11<<(scales-1))-1, +2for depth normals. No compact storage origin/pitch. :77-95 zero_outside clears full-storage prefix/suffix perbatch.
- kernels/PixelWiseTrain.cpp:179-295 pixel backwards already clear outside and dispatch ONLY owned_rows*W at global pointer offsets. Overexposure denominator uses original B,H,W.
- kernels/PerPixelLoss.cpp:240-323 RGB loss fwd/bwd dispatch work extent; raw stats combine disjoint global rows before normalize/round; globalH rowreduce scanszeros. :356-403 SSIM dispatch ceil(workRows/T)tiles. :508-540 coverageworkrows/fullstorage.
- shaders/multi_scale_loss.slang:338-405 RGB forward work rows; ownership guard onlystataccum. :488-597 backward work rows. Nonowned halo arithmetic exists but may be required.
- shaders/fused_ssim.slang:128-164 coverageworkrows; :176-419 substantial halo/moment/VJP computation before owned guard; final verticalgradient onlyowned. Producer-validity/dependency proof required before dropping halo work.
- kernels/PpispImage.cpp:113-148 forward selectsworkrows but fullH*Wdispatch; stagedbwd:258-280 launches fullceil(HW/64) groups plusreduce.
- shaders/ppisp_image.slang:147-173 guardsworkrows BEFORE color eval. :250-333 ownedVJP only but nonownedzero writes, params/shared reductions/partials evenemptygroups; finalreduce scansfullpartials. ScratchB*ceil(HW/64)*P.
- kernels/Bilagrid.cpp:590-706 unpatchedPPISP-RGBgrid fullpixel/griddomain launches withwork/ownedbounds.
- shaders/bilagrid_ppisp.slang:294-326 guardsbeforecolor; :394-470 gridgradcornerload/q16decode/barrier BEFORE ownedrangeclip; :563-601 imagegrad nonownedzero thenreturnbeforeinterpolation/VJP. Globalhi/(h-1),q16index/bounds,fullgridstrides must remain.
- app/ImageStripExecutor.cpp:1332-1420 native rawworker requestscompleteingestion, optionalwarpedallfaces, selectface, zeroprefixbelowgt_begin. Actual ingestiondispatchcost NOT attributed.
- Compactcamera: Gaussian-major projected rows interleavecameras (gid=idx/C,cid=idx%C); tile offsets indexINTERSECTIONS. Requiresrealgather/projectedIDmap/intersectionrewrite/VJPscatter; worldGaussianIDs/density stayglobal. Cannot usea contiguouscameraslice.

## Required output

1. Finite automatic state machine with exact advance/retire/block/complete criteria, including fallback after no measurable spatial savings. Explicitly distinguish evidence collection, implementation, correctness, microtiming and drained end-to-end time.
2. Concrete profiling/attribution scope: first bounded run count, metadata, existing tooling, what it can/cannot prove, and what decision quantitatively follows without a fake lower bound.
3. Smallest source changes worth considering; constraints preventing halo/phase/normalization drift and numerical evidence needed BEFORE timing. Specify how existing gates survive and how empty/full/boundary/odd/multiscale cases are covered, without unnecessary combinatorial suite.
4. Explicit numerical and quality limits: how to qualify a practical winner without posthoc thresholds, row-identity fiction, or unapproved long campaign. If only timing/correctness-screen success can be delivered, label it and don't claim deployable qualification.
5. Fallback architecture contract/evidence gate and boundaries: which of worldgradientDP/compactcamera is feasible/justified to implement autonomously now? State concrete deliverables, not 'ask later' at every decision.
6. Resource, cancellation/resume, checkpoint/source preservation, cleanup and final report requirements; exactly when a human is genuinely needed.
7. Top risks/disagreements with parent's proposed graph, and the key question you want the other expert to answer.
