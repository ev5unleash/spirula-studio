# Training parallelization: execution plan

Status: **DONE** 2026-11-03. Every track is terminal; Track R adopted, the rest closed (Phase 3). Owner: Evan.
Single writer: the main session.

This plan supersedes the private multi-GPU autonomous master, which is closed (`CPU_READINESS_CLOSED_UNQUALIFIED`,
SHA-256 `09361614a2f76d76c86aa55c94d33bde1212f814595fdfe933507fe17f15769c`), together with its readiness harness.
It also amends the never-run [camera-parallel gate](multi-gpu-training-camera-parallel-gate.md). For background, see
the [investigation report](training-investigation-report.md) and its [portfolio history](training-investigation/portfolio-history.md).

## Execution handoff

```text
Execution handoff
Goal: Find which ways of parallelizing Spirula training give real gains: more trainings per day, and/or one training
  reaching native quality sooner. Test each proposed path to a decision without beating a dead horse.
Active phase: none; the plan is done (Phase 3 summary).
Done when: tracks H, B, R, BR, S, T and C each have a terminal ledger entry (ADOPT, CLOSE with the named kill
  criterion, or BLOCKED with the named blocker), and the Phase 3 summary is written in this file.
Acceptance and evidence: the quality, speed and validity rules under "Ground rules"; one folder per run under the
  owner's private evidence root (outside the repository); ledger entries in this file.
Authority (owner, 2026-11-02): run this plan end to end within its budgets; run Vulkan GPU work on this host's
  2x RTX 3060 (AGENTS.md amended); commit locally; old master superseded; light protocol; margins per decision 4.
Exclusions: CUDA; push, PR or upstream merge; changing shipped defaults; productizing outside the branches named here;
  reopening a closed path without new evidence; any host change other than the owner actions in 0.6.
Prerequisites: none; 0.6 needs owner actions only if the two cards do not match.
Stop and ask Evan: GPU or engineering budget exhausted; any change to a margin, threshold, kill criterion or arm
  recipe; an authority or policy gap; a host change beyond 0.6; a problem still unsolved after the escalation
  ladder (two failed attempts per rung: task -> expert -> expert-max).
Readiness: DONE. Nothing is pending; reopening a closed track needs new evidence and the owner.
```

## Owner decisions, 2026-11-02

1. *"Whichever yields the best test results for our investigations. I want to ensure that we reasonably exhaust our
   proposed paths, but not beat a dead horse."* Both throughput and single-job tracks run. Each path gets one decisive
   screen and at most one predeclared fallback or extension, as listed below. Closed paths stay closed.
2. *"I'm using Nvidia GPUs but Vulkan, not CUDA. Our work with Vulkan should be agnostic to AMD or NVIDIA card."* Target
   hardware is this host's 2x RTX 3060 12 GB, through Vulkan. The AGENTS.md backend policy then deprecated "Vulkan
   execution on NVIDIA hardware"; decision 5 amended it.
3. The old master is superseded; the light protocol below replaces it.
4. Quality margins: the old master's mean margins are the primary rule; the Oct 21 gate's per-view rule is secondary.
5. *"Change that written policy."* `AGENTS.md` now deprecates only CUDA; Vulkan is supported on every vendor, NVIDIA
   included. `docs/testing.md` matches.
6. *"Keep the comparison to our 3060s then."* Every comparison runs on this host's two RTX 3060s.
7. *"Remove that AgentFeatureWorker restriction."* Remote workers no longer refuse NVIDIA GPUs. This plan does not use
   remote workers.
8. *"I agree with all of your recommendations."* The defaults below are approved.

## Ledger

Each entry is at most 120 words: change, authority, result, evidence, rollback.

| Date | Entry |
|---|---|
| 2026-11-02 | Plan created from the investigation report, a source-mapping pass and an Astra-max review. The review returned FAIL on the first draft; its findings are folded into Track C, the ground rules, 0.5 and 0.7. The old master is superseded without editing its sealed files; its accounting, counters and authority do not carry over. No runs, builds or code changes. Rollback: delete this file. |
| 2026-11-02 | Decisions 5–8. `AGENTS.md` and `docs/testing.md` now deprecate CUDA only; Vulkan on NVIDIA is supported. NVIDIA refusals removed from the remote-worker device filter, leader admission and GUI worker lists (`AgentFeatureWorker.cpp`, `AgentLeader.cpp`, `GuiApp.cpp`), the worker-picker text in 13 languages, and `sfm_bounded_schur_test`; `agent_leader_test` fixtures now report an NVIDIA GPU. Verification: see the next entry. Rollback: revert those files. |
| 2026-11-02 | Verification of decisions 5–8: incremental Vulkan build (GUI on) passed; headless suite 38/38 passed, including `agent_leader_test` with workers reporting an NVIDIA GPU for feature, reconstruction and training; `sfm_bounded_schur_test` passed on an RTX 3060 (vendor 0x10de). Font coverage and the comment budget pass. `check_i18n.sh` and `check_private_paths.sh` fail only on pre-existing lines this change did not touch. Not exercised: the GUI worker lists and a real remote worker. |
| 2026-11-02 | Owner: fix the older notes and project memory; git identity ev5unleash <ev5unleash@gmail.com>, set repo-local. Older notes now state the amended policy (`HANDOFF.md`, the device-scheduling, dataset-creation, headless-testing, headless-debugging and remote-worker notes, plus the report packet's overview, readiness chapter and source README); supersession banners added to the report and readiness chapter; packet `--verify-only` still passes. Project memory names this plan and the amended policy. Commits: worktree WIP `b2aa6aaf`, policy `91a2eea7`, then the report packet with this plan. No push. |
| 2026-11-02 | Owner: reuse the earlier dataset; 0.4 done (see 0.4). The old "2880² inputs" note was wrong: 537 views are 3840², and mixed sizes keep FPBO. Owner: admit remote workers on a Vulkan test, not a name. The leader (`SupportsReconstructionBuild`, `SupportsTrainingBuild`) and the GUI's training and reconstruction worker lists required "vulkan" in the GPU name, which real device names lack; they now rely on the Reconstruction and Training capabilities, which a worker advertises only after its Vulkan probe approves a device (`approved_devices`). `agent_leader_test` now reports "NVIDIA GeForce RTX 3060": it failed before the fix (neither worker became eligible) and passes after; headless suite 38/38. Not exercised: a real remote worker, the GUI lists. |
| 2026-11-03 | 0.3, first attempt: worktree on `investigation/parallel-training` at `18be06c` (path in the run index). Vulkan dev build (GUI off, backend tests on) passed; exe SHA-256 `510e0d611c58e39f865d52dff9a99daf40f76ecb29a3ce1e180ab2df4e38b11e`. Headless suite 16/17, so the gate is **not green**: `b1_merge_contract` fails on the unmodified base. Root cause: its fixture writes `{}` as `config.json`, and `config_from_json` reads a missing `scene_center` as `none` (legacy runs) while the default is `auto`, so the config hash cannot match. A test-fixture defect; `spirula.exe` does not link the test. Correction attempt 1 (fixture writes `scene_center: auto`) waits for the first window with no timing run. Phase 1 started on the strength of this; see the next 0.3 entry. |
| 2026-11-03 | 0.5 done. `reference/python/quality_gate.py` now implements the ground-rule quality rule: ordered `eval_views`, finiteness and view-count validity; fixed primary margins on the mean of run means; the per-view secondary rule; the noise guard; per-card `training_time` ratios (`path@card`). Exit 0 PASS, 1 FAIL, 2 INVALID, 3 INCONCLUSIVE. Self-check on throwaway synthetic files built from a real 108-view `metrics.json`: pass, PSNR fail, L1 fail, NaN, reordered views, a 3.5 dB worst view and a noisy native arm each gave the expected verdict; files deleted. Rollback: revert the file. |
| 2026-11-03 | 0.6, Track H: **MATCHED** (terminal). `uuid:94f229…` is `nvidia-smi` index 1 (bus 02), `uuid:6fd345…` index 0 (bus 01). Native, 2,000 steps: solo 195.9 vs 197.0 ms/update (0.6% apart); both at once, median busy SM clock 1,597 vs 1,515 MHz (5.4% apart). Both cards run at a 100 W power limit (default 170 W) on PCIe 4.0 x8, power-capped, `6fd345` 12 °C warmer; left unchanged (host change excluded). The 780 MHz stall did not recur. Either card may be used for timing; Track C stays eligible. GPU: about 0.7 h. Evidence: runs `H-*` in the evidence root. |
| 2026-11-03 | 0.7 done. Recipes frozen as listed in 0.7 (`B2` in full there). Checks on `6fd345`: N, B2, R, BR and R0 each started and ran 40+ updates with the recipe exactly in `config.json` and no other difference from N. A 60-update `SS_PROFILE=1` B2 run rasterized `cameras=2` on every update (N: `cameras=1`) and ran the `fpbo.fpbo` kernel once per update, with no FPBO-off warning. Exposures: B2's 15,000 updates cover about 29,969 images (488 batches per 975-image epoch); N's 30,000 cover 30,000. GPU: about 0.25 h. |
| 2026-11-03 | 0.3 done (correction attempt 1). `b1_merge_contract`'s fixture now writes `{"scene_center":"auto"}` (commit `8f814de9` on the base branch). Only that test target was rebuilt; `spirula.exe` SHA-256 is unchanged (`510e0d61…`), so the runs already made stand. Headless suite 17/17. Runs record `8f814de9` as their commit from here on; the exe hash is the binding identity. |
| 2026-11-03 | Stage 1. `training_time` s (shell wall s): `94f229` N-1 7,472 (7,690), B2-1 7,441 (7,649); `6fd345` N-2 8,029 (8,240), R-1 6,242 (6,437). B2/N = 0.996; R/N = 0.777. Native per update is 249 ms on `94f229` and 268 ms on `6fd345` (7% apart over a full run, against 0.6% in the 2,000-step qualification; `6fd345` runs 12 °C hotter and thermally throttles), so timing stays same-card as the rules require. All four runs exited 0 with 108 finite views. GPU so far: about 9.3 h. |
| 2026-11-03 | **Track B: CLOSE** (stage-1 kill criterion: B2's `training_time` is 0.4% lower than N-1's, not ≥10%). B2 costs 496 ms per update, 248 ms per image, the same per image as native (249 ms); the 60-update profiles agree (2.0× per update). The earlier 20% per-image gain did not reproduce on this base. No fallback (it is for a quality FAIL) and no B4 (it needs a PASS). Informational only: B2-1 was inside all six primary margins against N-1/N-2. Evidence: runs `N-1`, `B2-1`, `checks/prof-*`. |
| 2026-11-03 | **Track BR: CLOSE** (precondition: both B and R must PASS; B closed). **Track C: CLOSE** (Phase 2 precondition: Track B must PASS; B closed). The camera-parallel prototype was not rebuilt or run. |
| 2026-11-03 | Track R passes stage 1 (R/N = 0.777 on `6fd345`). Stage 2: R-2 on `6fd345`, R-3 on `94f229`, then N-3 on `94f229` with a filler native N-4 on `6fd345` so both cards stay busy. N-4 enters the quality decision only as one of the noise guard's two extra native runs. |
| 2026-11-03 | **Track R: ADOPT** (`--progressive-resolution 1`, upstream defaults). Quality rule, R-1..3 against N-1..3: PASS. All six primary metrics inside their margins (PSNR +0.009 dB, cc_PSNR −0.003 dB, SSIM +0.0003, cc_SSIM +0.0006, L1 −0.05%, cc_L1 +0.16%); secondary at most 6/108 views per metric, worst view −1.15 dB cc_PSNR; noise guard clear (native PSNR range 0.047 dB). Shell wall, same card: `94f229` R-3 6,030 s vs N-1/N-3 mean 7,645 s (−21.1%); `6fd345` R-1/R-2 mean 6,389 s vs N-2 8,240 s (−22.5%). `training_time` ratios 0.782 and 0.770. All exits 0, 108 finite views each. No fallback needed. GPU so far: about 17 h. Evidence: runs `N-1..3`, `R-1..3`, `R-stage2-gate.json`. |
| 2026-11-03 | **Track T: CLOSE** (stage-1 kill criterion: combined throughput below 1.2× of one run). On `94f229`, other card idle, native 3,000 updates: one alone ran 5.04 updates/s (595 s `training_time`, 783 s shell); two at once ran 4.14 updates/s combined (0.82×; 1,427 and 1,449 s, shell 1,741 and 1,786 s), so two concurrent jobs finish later than the same two run back to back. Peak card memory 2.9 GB alone, 5.1 GB for the pair (`engine_vram` 1.57–1.75 GB each). One job per GPU stays the rule; no scheduler change. GPU: about 0.7 h. Evidence: runs `T-*`. |
| 2026-11-03 | **Track S: CLOSE** (stage-1 kill criterion). Nsight Systems is not installed, so `SS_PROFILE=1` only: two resumes of N-4's step-16,000 full checkpoint on `94f229` (other card idle), 100 and 200 updates, differenced to drop startup and eval. Per update: 254 ms wall with profiling (238 ms without), 235 ms of GPU kernels, so GPU idle is 7.6% profiled and about 1% unprofiled, under 10%. Uploads 8 per update (4.4 ms), readbacks 6 (2.2 ms). Kernels: raster backward 70.6 ms (30%), blur-tolerant SSIM backward 49.1 (21%), raster forward 39.7 (17%), bilateral-grid/PPISP backward 30.4 (13%). The named example, folding blur and blur-adjoint into fused SSIM, is worth at most 4.5 ms (1.8%); no other specific change promising ≥5% was identified. GPU: about 0.2 h. |
| 2026-11-03 | Phase 3 written. All seven tracks are terminal: H MATCHED, R ADOPT, B, BR, T, S and C CLOSE. GPU used: about 18 h of 50. N-4's intermediate checkpoints were deleted after Track S (steps 16,000 and 30,000 kept). No push, no shipped default changed. |
| 2026-11-04 | **R re-checked after merging upstream v2026.10.30** (`ac2cdd30`, exe SHA-256 `ef5c36ba…`). 5 R + 5 N runs, alternating cards. Shell wall, same card: `94f229` R mean 5,296 s vs N 6,767 s (−21.7%); `6fd345` 5,750 s vs 7,288 s (−21.1%). Every primary mean and the per-view rule pass (R equal or better on all six), but the merged native arm's own spread exceeds the SSIM, L1 and cc_SSIM margins at 3+3 and 5+5, so the rule reads INCONCLUSIVE and certifies nothing as a default. R stays opt-in, now also in the GUI (`8b1f96a2`). `metrics.json` from this build has no `eval_views`; scoring borrowed N-1's order (per-view PSNR correlation ≥0.995). GPU: about 35 h of 50. Evidence: private `checks/merged-gate/gate5.json`. |
| 2026-11-04 | **R on a second dataset** (a 1,198-image two-camera rig capture, 107 eval views; build `4d956521…` with `eval_views`). 2 R + 2 N, alternating cards. Shell wall, same card: `94f229` 5,989 s vs 7,305 s (−18.0%); `6fd345` 6,684 s vs 8,204 s (−18.5%). Primary means all pass (R better on five, cc_SSIM −0.0014 inside its margin), but SSIM regresses on 20/107 views (secondary FAIL) and native cc_SSIM spread exceeds its margin: INCONCLUSIVE. Adding two runs per arm would pass the 50 GPU-hour cap (about 43 h used), so the track stops here. **R stays opt-in; no default change.** Evidence: private `checks/D-gate.json`. |

**Defaults** (proposed by the planner, approved by the owner 2026-11-02):
- **Execution base:** clean commit `18be06c` on a new branch `investigation/parallel-training`.
- **Thresholds:** continue past stage 1 at ≥10% lower `training_time`; adopt at ≥10% lower shell wall.
- **Noise guard:** if the native arm's own spread is too wide, add two runs per arm, once.
- **Fallbacks and extension:** `B2β` and `R0` as fallbacks; `B4` as Track B's extension.
- **LPIPS off in screens:** weights are not bundled, and the margins use six other metrics.
- **Track C** is closed on an unmatched pair.
- **Budget cap:** 50 GPU-hours.
- **No least-busy Auto device placement:** explicit per-row GPUs already spread jobs.

## Ground rules (light protocol)

- **Source and binary.** Each comparison uses one commit, one build and one recorded exe SHA-256, plus one dataset and
  one GPU model. A source change starts a new baseline: native runs must be repeated.
- **Run template** (cmd; `%VARS%` are recorded in the private run index, never in the repository):
  ```bat
  set SS_PROFILE=
  set SSPLAT_PROFILE=
  set SS_TRAIN_PERF=1
  build_vulkan\spirula.exe train 3dgs --data %DATASET% --device %DEV% ^
    --output-dir-prefix %RUNS% --output-dir-name <track>-<arm>-<n> ^
    --eval-mode fraction --disable-viewer 1 --keep-viewer-alive 0 --eval-lpips 0 <arm flags>
  ```
  `SS_PROFILE` and `SSPLAT_PROFILE` switch profiling on by their mere presence, so unset both, not set to 0. Wall time is
  measured from shell launch to process exit.
- **Records per run:**
  - the exact command and environment, the exe SHA-256, the commit and the device UUID;
  - start and end time (UTC), exit code and shell wall time;
  - the stdout/stderr log, the run's `config.json`, `metrics.json` and perf CSV;
  - for runs used in timing comparisons, an `nvidia-smi` clock log sampled every second.

  Keep failed runs.
- **Concurrency.** One training per card, except in Track T. Keep the host otherwise idle. When both cards run, keep
  both busy in every phase so CPU and disk contention stays symmetric.
- **Timing comparisons stay on one card**, reported as candidate/native ratios per card. If 0.6 ends UNMATCHED, only
  the healthy card's runs count for timing.
- **Quality rule** (decision 4). It reads each run's `metrics.json`:
  - **Validity:** every run has the same ordered `eval_views` list, all values are finite, and there are 108 held-out
    views. An invalid run is rerun once; if it is invalid again, the track is BLOCKED.
  - **Primary** (per metric, mean of the run means): PSNR and cc_PSNR at least native − 0.10 dB; SSIM and cc_SSIM at
    least native − 0.002; L1 and cc_L1 at most native × 1.01.
  - **Secondary** (Oct 21 gate rule): per metric, at most 10% of views may be worse than native by more than
    max(that view's native range, 0.25 dB / 0.005 / 0.002); no view may be more than 3 dB worse in raw PSNR.
  - **Noise guard:** if the native arm's own range of run means exceeds a metric's primary margin, the result is
    INCONCLUSIVE. Add two runs per arm once and decide on 5+5; if it is still inconclusive, do not adopt.
  - Native runs are shared between tracks only while the exe, dataset and protocol are unchanged.
- **Speed rule.**
  - Continue past stage 1 only if the candidate's `training_time` is ≥10% lower than native's on the same card.
  - Adopt only if quality PASSES and the mean shell wall is ≥10% lower than native's, comparing same-card pairs.
- **Failures.** A crashed or invalid run is kept, fixed and rerun once. A second failure of the same arm stops the
  track and goes up the escalation ladder.
- **No moving goalposts.** No post-hoc change to a margin, threshold or arm recipe. Any change needs the owner and a
  ledger entry, and voids the runs made under the old rule.
- **Dead-horse rule.** Each track gets its screen plus at most one predeclared fallback or extension. CLOSE is final,
  unless the ledger records evidence that did not exist at closure (for example, new hardware) and the owner agrees.
- **Budget.** 50 GPU-hours across Phases 1–2 (per-track estimates in the budget table). Engineering estimates are
  listed per track. Exceeding either means asking Evan.
- **No harness machinery:** no job objects, supervisors, journals, custody or leases, storage-metadata bounds or
  correction counters.

## Phase 0: prerequisites

Status: DONE 2026-11-03 (ledger); 0.6 ended MATCHED.

**0.1 Policy (P0). Done 2026-11-02.** Option (a): `AGENTS.md` now deprecates only CUDA and supports Vulkan on any
vendor, NVIDIA included (decision 5).

**0.2 Git identity and preservation. Done 2026-11-02.** Repo-local identity ev5unleash <ev5unleash@gmail.com>, shared by
the linked worktrees. Local commits, no push:
- **The investigation worktree:** its 70 uncommitted paths, including the camera-parallel prototype, are commit
  `b2aa6aaf` on the new branch `investigation/strip-proof-wip`.
- **This checkout:** the policy change is `91a2eea7`; the report packet, this plan and the gate doc follow it on
  `continue/device-job-scheduling-headless`.

**0.3 Execution base (agent). Done 2026-11-03** after a test-fixture fix (ledger).
- **Create the base.** Run `git worktree add <path> -b investigation/parallel-training 18be06c`. That commit is
  upstream/master `9a24f099` plus fork commits, and it has the features this plan relies on:
  - the `progressive_resolution*` options;
  - `SS_TRAIN_PERF`, `eval_lpips` and the `eval_views` list in `metrics.json`;
  - blur-tolerant SSIM as the default loss.
- **Build and test.** Run `build_develop.bat -DSS_BACKEND=vulkan -DSS_BUILD_GUI=OFF -DSS_BUILD_BACKEND_TESTS=ON`, then
  `cmake -E chdir build_vulkan ctest -L headless --output-on-failure --no-tests=error`.
- **Record or fall back.** On green, record the commit and the exe SHA-256. After two failed attempts, escalate. The
  fallback base is this checkout (`5d60cf7`); Track R is then BLOCKED, and timing comes from `metrics.json` and the logs.
- **Why not this checkout.** It is 168 commits behind upstream/master. It lacks progressive resolution and the perf
  CSV, and the prior batch-two evidence came from the newer tree.

**0.4 Dataset. Done 2026-11-02.**
- The dataset the earlier runs used; its path is in the private run index (`training-parallelization/run-index.md`
  under the evidence root).
- COLMAP model: 1,083 registered views from four thin-prism fisheye cameras. Two cameras are 3840² (537 views) and
  two are 2880² (546 views); 1,104 JPEGs, 1.37 GB.
- `--eval-mode fraction` gives 975 training and 108 held-out views.
- Mixed sizes keep FPBO. A batch comes from one same-size group (`build_index_groups_member` in `DataManager.cpp`), and
  with `warp_to_pinhole` off each fisheye renders in one pass. FPBO turns off only under `split_batch` at batch sizes
  above 1, hence `--split-batch 0` in the batch-two arms.
- If the dataset becomes unavailable, the owner names a replacement with at least 100 held-out views before Phase 1.

**0.5 Scorer (agent). Done 2026-11-03.**
- **Update `reference/python/quality_gate.py`** to implement:
  - the quality rule above: fixed primary margins, the per-view secondary rule and the noise guard;
  - an ordered `eval_views` identity check and a finiteness check;
  - per-card timing ratios from `training_time`.
- **Why:** today it checks only list presence and lengths. Its old aggregate L1 floor (0.001, about 1.8% of
  cc_L1 0.0547) is looser than the 1% margin.
- **Self-check** with throwaway synthetic files (pass, fail, NaN, reordered views); do not commit them.

**0.6 Hardware qualification, Track H (agent plus owner actions; about 1.5 GPU-hours). Done 2026-11-03: MATCHED.**
- **History:** in dual-GPU runs, card A sat at about 780 MHz and 47 W while card B ran at about 1,950 MHz. Solo, they
  reached 1,425 vs 1,882 MHz. The cause is unknown.
- **Steps:**
  1. Map the Vulkan selectors `uuid:94f229c65f9bdd9e1ca44b33fd0e4ed9` and `uuid:6fd345f7412111720f865c1655e51660` to
     `nvidia-smi` indices.
  2. Run the native arm for 2,000 steps solo on each card, then on both at once. Log
     `nvidia-smi --query-gpu=index,uuid,clocks.sm,clocks.max.sm,power.draw,power.limit,power.default_limit,temperature.gpu,utilization.gpu,clocks_throttle_reasons.active,pcie.link.gen.current,pcie.link.width.current --format=csv -l 1`.
  3. **MATCHED** means solo ms/update within 5% of each other, and median SM clocks within 10% when both run at once.
  4. If not matched, the owner tries at most two mitigations and the test is repeated after each:
     - set NVIDIA Control Panel power management to "Prefer maximum performance";
     - restore the default power limits;
     - check the power cables, PCIe slot and power supply.
- **Outcome:** MATCHED means either card can be used for timing and Track C stays eligible. UNMATCHED means timing uses
  the healthy card only and Track C is CLOSED, because every comparison stays on this pair (decision 6).

**0.7 Arm recipes (agent, CPU-only). Done 2026-11-03.** Freeze these flag sets in the ledger before Phase 1:
- **`N` (native):** the run template only, 30,000 updates.
- **`B2` (batch two):**
  - **Flags:** `--num-iterations 15000 --max-batch-per-epoch 488 --split-batch 0`.
  - **Step-keyed knobs halved:** on `18be06c`, these are `refine_every`, `refine_start_iter`, `refine_stop_num_iter`,
    `refine_stop_iter`, the third value of `long_axis_split_opacity_k`, `sh_degree_warmup_every`,
    `background_noise_warmup`, `distortion_reg_warmup`, `normal_reg_warmup`, `alpha_reg_warmup`, `median_warmup`, the
    `bilagrid*_lr_warmup` fields, `ppisp_lr_warmup`, `steps_per_save`, and `reg_warmup_length` and `supervision_warmup`
    if they are nonzero. Grep `TrainConfig.h` again for any other integer field measured in steps.
  - **Learning rates:** Adam-family rates and their `_final` values ×√2; AdaGrad rates and `noise_lr` unchanged.
  - **Recipe source:** the executed batch-two quality arm's `config.json`, from the run folders in the private
    evidence; the run is described in
    [the archived execution plan](training-investigation/history/repository/multi-gpu-training-execution-plan.md),
    "Completed ordinary quality screen". If it cannot be found, use the gate's six splat rates ×√2 and log the
    deviation.
- **`R` (progressive resolution):** the template plus `--progressive-resolution 1`. Upstream defaults then apply:
  training starts at 1/4 resolution, reaches full resolution at 30% of the run, and the splat budget follows the
  resolution.
- **`BR`:** `B2` plus `--progressive-resolution 1`.
- **Checks** (one card, up to 15 minutes):
  - each arm starts;
  - B2 actually runs two images per update;
  - FPBO stays active in B2 (a short `SS_PROFILE=1` run shows the FPBO stage);
  - each `config.json` matches its recipe.
- **Exposures:** record the actual images seen per run. 15,000 batch-two updates come to about 29,970 images, because
  every 975-image epoch ends with one single-image batch.
- **Frozen `B2` flags** (2026-11-03; ×√2 values from the `18be06c` defaults):
  `--num-iterations 15000 --max-batch-per-epoch 488 --split-batch 0 --refine-every 50 --refine-start-iter 250
  --refine-stop-num-iter 1250 --refine-stop-iter 7000 --long-axis-split-opacity-k 0.5 0.55 7500
  --background-noise-warmup 1000 --distortion-reg-warmup 3000 --normal-reg-warmup 3000 --alpha-reg-warmup 6000
  --median-warmup 3000 --bilagrid-lr-warmup 500 --bilagrid-depth-lr-warmup 1000 --bilagrid-normal-lr-warmup 1000
  --ppisp-lr-warmup 250 --steps-per-save 1000 --color-shift-reg-ema-period 375 --means-lr 0.000362039
  --means-lr-final 4.52548e-06 --scales-lr 0.0282843 --scales-lr-final 0.00707107 --quats-lr 0.00212132
  --opacities-lr 0.0353553 --features-dc-lr 0.00707107 --features-sh-lr 0.000353553 --features-sb-lr 0.00353553
  --background-dc-lr 0.00353553 --background-sh-lr 0.000707107 --bilagrid-lr 0.00282843
  --bilagrid-lr-final 0.000141421 --bilagrid-depth-lr 0.00282843 --bilagrid-depth-lr-final 0.000141421
  --bilagrid-normal-lr 0.000707107 --bilagrid-normal-lr-final 5.65685e-05 --ppisp-lr 0.00282843
  --ppisp-lr-final 2.82843e-05`.
  The recipe source was found (`quality-b2-lr1.41421`); its changed fields are exactly these, including
  `color_shift_reg_ema_period`, which the list above missed. `sh_degree_warmup_every`, `reg_warmup_length` and
  `supervision_warmup` are 0 on this base and stay 0. `dead_after_epochs` is in epochs and needs no change. With
  AdaGrad on for the bilateral grid and PPISP, their Adam rates are inert; they are scaled as in the source.

## Phase 1: screens

Status: DONE 2026-11-03. R adopted; B, T and S closed at stage 1.

**Order of runs:**
1. **Stage-1 pairs**, sequentially on each card:
   - card X runs `N-1`, then `B2-1`;
   - card Y runs `N-2`, then `R-1`;
   - if the cards are UNMATCHED, the B2 pair goes on the healthy card.

   This takes about 3.5 hours.
2. **Replicates** for the tracks that passed stage 1, balanced across the two cards.

Tracks T and S each take short slots on the healthy card.

### Track B: two cameras per update on one GPU

Status: **CLOSED** 2026-11-03 at stage 1: B2's `training_time` was 0.4% lower than native's, not ≥10% (ledger).
- **Hypothesis:** at half the updates and √2 learning rates, B2 matches native quality with ≥10% less wall time.
  - **Prior timing:** about 20% less time per image on a 3060 with fixed inputs (196 vs 156 ms; one input differs).
  - **Prior quality:** one unpaired from-scratch run stayed inside all six mean margins: PSNR −0.019 dB, cc_PSNR
    −0.041 dB. Per view, it was better on 43–55 and worse on 53–65 of 108.
- **Stage 1:** `N-1` against `B2-1` on the same card. CLOSE the track unless B2's `training_time` is ≥10% lower.
- **Stage 2:** `B2-2` and `B2-3`, with `N-2` and `N-3` as the native replicates; the quality rule decides.
- **Fallback (only on FAIL): `B2β`.**
  - **What:** B2 plus the Grendel momentum rule (β1 = 0.81, β2 ≈ 0.998).
  - **Code needed:** Adam's betas are hard-coded (`kFpboBeta1`/`kFpboBeta2` in `fpbo.slang`, and the fused Adam path).
    They need config rows with `TrainFields.h` entries: about 0.5–1 day plus one reviewer pass.
  - **Test:** three runs; a FAIL closes the track.
- **Extension (only on PASS): `B4`.**
  - **Flags:** `--num-iterations 7500 --max-batch-per-epoch 244`, step-keyed knobs quartered, Adam rates ×2.
  - **Test:** stage 1 runs against `B2-1` on the same card and continues only at ≥10% faster than B2. Then two more
    runs, judged by the quality rule against native.
  - **Result:** adopt the largest batch size that passes.
- **Budget:** about 4.4 GPU-hours for B2, plus about 4 for the fallback or about 3.5 for the extension.

### Track R: progressive resolution (already in upstream)

Status: **ADOPTED** 2026-11-03: quality PASS on 3+3 runs, shell wall 21–23% lower on both cards (ledger).
- **Hypothesis:** training at reduced resolution early, with a matched splat budget, keeps final quality with ≥10%
  less wall time. [DashGaussian](https://arxiv.org/abs/2503.18402) reports about 46% on other backbones. No code is
  needed.
- **Stage 1:** `N-2` against `R-1` on the same card. CLOSE unless R's `training_time` is ≥10% lower.
- **Stage 2:** `R-2` and `R-3`; the quality rule decides.
- **Fallback (only on FAIL): `R0`**, which is R with `--progressive-splat-budget 0` (resolution schedule only). Three
  runs; a FAIL closes the track.
- **Budget:** about 4–5 GPU-hours, plus about 4 for the fallback.

### Track BR: stacking B and R

Status: **CLOSED** 2026-11-03: Track B did not pass (ledger).
- **Test:** three `BR` runs, judged by the quality rule against native.
- **Result:** ADOPT if the wall time is ≥10% lower than the better of B and R; otherwise adopt the better single
  candidate.
- **Budget:** about 3–4 GPU-hours.

### Track T: more trainings at once

Status: **CLOSED** 2026-11-03 at stage 1: two jobs on one card gave 0.82× the throughput of one (ledger).
- **What already works:** GUI Batch rows with a GPU chosen per row, or one `spirula train --device` per card. This gave
  about 2× throughput on two cards in the investigation.
- **Stage 1** (healthy card, about 1 GPU-hour): run two native trainings at once for 3,000 steps, against one alone.
  Measure the combined updates per second and the peak VRAM (`engine_vram`).
- **Stage 2** (only if combined throughput is ≥1.2× of one run):
  - **Change:** add a per-device job limit to the scheduler's admission (`JobScheduler.cpp`, on
    `continue/device-job-scheduling-headless`).
  - **Check:** a GUI Batch smoke test with two rows on one GPU.
  - **Effort:** about 0.5–1 day plus a reviewer.
- **Below 1.2×:** CLOSE; one job per GPU remains the rule.

### Track S: single-GPU stalls and hot spots, same training math

Status: **CLOSED** 2026-11-03 at stage 1: GPU idle under 10% and no kernel change worth ≥5% found (ledger).
- **Stage 1** (healthy card, about 0.5 GPU-hours):
  - **Profile:** about 100 updates past step 15,000 of an `N` run, with Nsight Systems (Vulkan trace) if installed, plus
    one `SS_PROFILE=1` run.
  - **Stalls:** quantify GPU idle time per update, including:
    - camera and photo uploads that stall all queues;
    - the readback of the visible-splat count;
    - the readback of the tile-intersection count used to size buffers.
  - **Top kernels:** on ~228 ms/update with profiling on, the earlier P22 profile named raster backward (~47 ms),
    blur-tolerant SSIM (~40 ms; blur, fused SSIM and blur-adjoint passes) and appearance-grid backward (~36 ms).
- **CLOSE** if GPU idle time is under 10% of the update's wall time, and no single kernel change promises ≥5%. One
  example of such a change: folding the blur and blur-adjoint passes into the fused SSIM kernel.
- **Stage 2:** implement at most two items, best measured payoff first. Each item must:
  - keep the training math unchanged;
  - pass the headless suite and the relevant parity test;
  - cut `training_time` by ≥5% on a same-card pair of native runs (before vs after), with quality within margins from
    one run each, since the math is unchanged.
  
  Overflow handling must never allow an unchecked write or optimizer step (`IntersectTile.cpp`): guard the writes on
  the GPU and skip the update there, not one step later. Revert any item that misses its target. Effort is about 2–4
  days plus a reviewer.
- **Budget:** about 4 GPU-hours.

## Phase 2: single-job multi-GPU (Track C)

Status: **CLOSED** 2026-11-03: Track B did not pass, so the precondition fails (ledger).
- **Preconditions:** 0.6 ends MATCHED, and Track B PASSES (two cameras per update is acceptable). Otherwise CLOSE.
- **Trade-off:** two cards that each render one camera use more total GPU time than one card rendering both (estimated
  1.07–1.33× native GPU-seconds, against about 0.8× for B2 on one card). C helps one job finish sooner; Track T gives
  more throughput.
- **Stage 1: re-measure the old prototype** (about 1–2 GPU-hours).
  - **Build** `investigation/strip-proof-wip`.
  - **Run:** repeat the raw-GT camera-parallel timing on the qualified pair: three alternating pairs of native batch two
    against camera-parallel, each with 8 warm-up updates followed by two blocks of 12. The commands are in that tree's
    `docs/testing.md`, "Experimental camera-parallel batch 2".
  - **Checkpoint:** it needs a step-10,000 native checkpoint of the same dataset; make one if the old one is gone
    (about 40 minutes).
  - **History:** on the unmatched pair, the prototype was 13–30% slower than native batch two.
  - **CLOSE** if both hold: it is still ≥10% slower on average, and the per-update transfer-plus-wait time (measured
    from timestamps) exceeds the camera-1 pixel work it offloads.
  - **Also CLOSE** after two failed attempts to run the prototype; never bypass its admission checks.
- **Stage 2: compact transport** (about 1–2 weeks plus a reviewer).
  - **Authority GPU:** keeps projection, the FPBO/optimizer, topology and appearance state.
  - **Sent to the worker GPU:** only camera 1's compacted screen rows, that camera's appearance tables, and the global
    loss and mask denominators.
  - **Worker GPU:** bins, sorts, rasterizes, applies appearance, and computes camera 1's loss and its backward pass.
  - **Returned:** compacted screen cotangents, density numerators and denominators, per-scale loss statistics and
    appearance gradients.
  - **Reuse:** the camera-slicing code in `ImageStripExecutor.cpp` (camera mode).
  - **Gate:** three alternating pairs in which camera-parallel is ≥10% faster than native batch two in every pair,
    with no reversal in the late block and the existing numerical checks unchanged. A miss closes the track.
- **Stage 3:** three full runs compared with Track B's B2 runs, judged by the quality rule. ADOPT if the wall time is
  ≥10% lower than B2's.
- **Not planned: replicating the optimizer on both cards.** The replicas cannot stay identical:
  - densification pairs relocated splat slots in atomic-counter order (relocation mask in `densify.slang`);
  - the bilagrid smoothing term reads neighbours that other workgroups already updated (`bilagrid_optim.slang`
    header).

## Phase 3: wrap-up

Status: **DONE** 2026-11-03. The optional confirmation was not run.

**Summary.** About 18 of the 50 GPU-hours were used, all on this host's two RTX 3060s through Vulkan, with one exe
(`510e0d61…`) built from `18be06c` and one dataset (975 training and 108 held-out views).

| Track | Terminal state | Measured |
|---|---|---|
| H | MATCHED | Solo 0.6% apart; median SM clocks 5.4% apart with both cards running. Both cards are capped at 100 W. |
| B | CLOSE at stage 1 | B2 0.4% faster than native per run; per image it costs the same (248 vs 249 ms). |
| R | **ADOPT** | Quality PASS on 3+3 runs; shell wall 21.1% and 22.5% lower on the two cards. |
| BR | CLOSE | Needs B to pass. |
| T | CLOSE at stage 1 | Two jobs on one card: 0.82× the throughput of one. |
| S | CLOSE at stage 1 | GPU idle 7.6% profiled (about 1% unprofiled); no specific kernel change worth ≥5% found. |
| C | CLOSE | Needs B to pass. |

**Recommendations.**
- **Single job sooner:** `--progressive-resolution 1` with its upstream defaults (start at 1/4 resolution, full
  resolution at 30% of the run, splat budget following the resolution). About 21–23% less wall time at native
  quality on this dataset. This plan changes no shipped default; making it the default is the owner's call.
- **More jobs per day:** one training per GPU, one GPU per job, as GUI Batch rows or `spirula train --device` already
  allow. Do not stack two jobs on a card, and do not split one job across cards.
- **Not worth pursuing on this hardware:** batch two per update, camera-parallel or any other multi-GPU single-job
  scheme built on it, and two jobs per card.

**What to port to the product branch** (the port is out of scope here). `continue/device-job-scheduling-headless` is
168 commits behind upstream and lacks progressive resolution, so the port is upstream's `progressive_resolution*`
options with their schedule code, plus the `b1_merge_contract` fixture fix (`8f814de9`) wherever that test runs on
the post-merge config reader. The scorer already lives on the product branch.

**Observed, not tested:** in late training a native update took 238 ms on `94f229` alone and 279 ms with the other
card also training (N-1 at steps 16,000–16,200), while the 2,000-step qualification showed no such gap. If two-card
throughput matters, the cause is worth a separate check (host CPU, PCIe or disk contention); this plan does not
claim it.

- **Summary**, written in this file:
  - each track's terminal state and measured gain;
  - recommended presets and defaults;
  - what to port to the product branch (the port itself is out of scope).
- **Optional confirmation**, for adopted changes only: more seeds, or measuring time-to-quality on a checkpoint grid.

## Closed paths

Do not reopen without new evidence.

| Path | Result | Source |
|---|---|---|
| Splitting one camera's update across GPUs: G1, image/row strips, RGB-grid, replicated world W0–W6, the 100-W uneven split | All slower or mixed (7.0×, +64–75%, +68–77%, 12–24% slower); the 100-W experiment was retired | [portfolio](training-investigation/portfolio-history.md) §2–5 |
| Spatial ownership, B1/B2 | Short wall-time gains, but quality deficits of 0.6–2.5 dB | portfolio §2 |
| O1 out-of-core training | About memory capacity, not speed; tested schedules not admitted | portfolio §2 |
| PPISP offload | Moves ~199 MB to save ~2.5 ms | portfolio §3 |
| Camera-parallel with a replicated optimizer | Replicas cannot stay identical (Phase 2) | Astra review, 2026-11-02 |
| SSIM/raster/bilagrid rewrites justified only by the literature | Already fused, splat-owned and gather-reduced; only Track S's profile may reopen a kernel | source mapping, 2026-11-02 |
| Batch two per update on one GPU (B2) | 0.4% faster per run; no per-image saving on `18be06c` | ledger, 2026-11-03 |
| Two trainings on one GPU (T) | 0.82× the throughput of one | ledger, 2026-11-03 |
| Single-GPU stall removal (S) | GPU idle under 10%; largest named fusion is 1.8% | ledger, 2026-11-03 |

## Budget summary

Estimates assume a 3060: native ≈ 1.8 h per run, B2 ≈ 1.45 h; R and BR are unmeasured.

| Track | GPU-hours | Engineering |
|---|---|---|
| 0.6 hardware | ~1.5 | owner actions |
| N (three shared runs) | ~5.4 | none |
| B (+ fallback or extension) | ~4.4 (+~4) | 0.5–1 day for the `B2β` fallback only |
| R (+ fallback) | ~4–5 (+~4) | none |
| BR | ~3–4 | none |
| T | ~1 | 0.5–1 day for stage 2 only |
| S | ~4 | 2–4 days |
| C | ~2 + ~6 | 1–2 weeks |
| **Cap** | **50** (worst case above ≈ 41) | ask before exceeding |
