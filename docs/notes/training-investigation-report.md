# Training and multi-GPU investigation: complete portable report

Report snapshot: **2026-11-01**. Covers the retained investigation from the September spatial/distributed experiments through the November 1 CPU-readiness closure, plus its preparation/SfM dependencies. This is a retrospective report and source/evidence handoff—not a new experiment plan, live campaign ledger or execution grant.

## Bottom line

**No qualified comparable-quality, complete single-training speedup has been established.** Native remains the reference. Several real implementation and correctness milestones passed; several specific implementations failed timing or quality; other avenues stopped at preparation or safety gates and remain scientifically unresolved. Those outcomes must not be collapsed into either “multi-GPU works” or “multi-GPU cannot work.”

Latest state: **`CPU_READINESS_CLOSED_UNQUALIFIED` / `UNQUALIFIED_SOURCE_ADMISSION_BLOCKED`**. Live authority **NONE**. Full CPU qualification and A0 are **not admitted / not run**; M1 is **not ready**. Two fresh completed correction attempts are exhausted. There is no automatic retry, old-counter reset or transferred GPU permission.

**Superseded 2026-11-02:** the owner retired the master and its readiness harness. Current work follows the [training parallelization execution plan](training-parallelization-execution-plan.md); this report remains the historical record.

The package preserves more than conclusions: original experiment notes as privacy-redacted snapshots, selected closure/source evidence with original-versus-exported hashes, exact native/build-input source overlays, and a fresh-host reconstruction procedure. Scientific datasets, checkpoints, proprietary model weights, SDKs and historical native binaries are not bundled.

**Publication prerequisite:** this report and its packet must be committed and published to the repository/ref the receiving host will pull. Compilation of this report does not itself commit, push or publish anything. Until the owner publishes it, the new files exist only in this checkout.

## Reading order and packet map

| File / directory | Purpose |
|---|---|
| [Portfolio history](training-investigation/portfolio-history.md) | Every explored scientific/engineering avenue, observations, failures, unresolved alternatives and evidence locators |
| [Measurement, containment and readiness](training-investigation/readiness-and-continuation.md) | Measurement traps, storage/audit history, supervision failures, current blockers, closed accounting and execution handoff |
| [Source recovery instructions](training-investigation/source/README.md) | Exact source packaging contract, offline verification/reconstruction and source limitations |
| [History/evidence manifest](training-investigation/provenance/history-manifest.json) | Exhaustive exported-file inventory, original/export hashes, redactions and exclusions |
| [Source manifest](training-investigation/provenance/source-manifest.json) | Base-relative additions/replacements/deletions, modes, hashes and overlay identity |
| `training-investigation/history/repository/` | Full relevant retained repository notes; older ACTIVE/proposed instructions are historical, not current authority |
| [Archived master](training-investigation/history/authority/multi-gpu-autonomous-master-plan.md) | Derived copy of the sole latest master ledger and complete accepted scientific contract |
| `training-investigation/evidence/` | Selected derived private-campaign receipts, assessments, binding metadata and inert helper-source renderings |
| [Investigation source overlay](training-investigation/source/investigation-overlay.zip) | Exact selected native/build inputs, including later committed-base differences and dirty source |
| [Original report-checkout edits](training-investigation/source/report-checkout-overlay.zip) | Separate preservation of the three pre-existing report-checkout changes; not a merge into the investigation tree |

Use manifests to distinguish “included,” “excluded with reason,” and “external/missing.” A prose quotation is not a raw-metric receipt. Hash-bound original references inside redacted records describe the original private bytes, **not** the newly exported bytes.

### Packet coverage and limits

- **36 available campaign folders**, all with selected evidence; **3,536 unique derived payload files**, **3,633 original-source bindings**, **73 expanded text-only archives**, and **4,831 explicit exclusions**. Final selected payload bytes and integrity bindings are recorded in the manifests and verification record.
- The exact latest native/build-input archive is **9,999,220 bytes / 1,793 ZIP members**: 571 additions, 1,222 replacements and 75 deletions against the report base; the selected result inventory is 1,804 files. Exact checkout bytes include CRLF differences that Git's normalized diff does not count as changes. The separate three-file report-edit archive is **7,658 bytes**.
- Relevant full historical notes and the latest master are retained, not replaced by this synthesis. Early raw runs on other hosts, large/raw streams, payloads, historical native versions/diffs and redundant per-call source inventories are not losslessly packaged. Exclusions remain visible; the latest source archive is not an archive of every historical executable.
- Inspection copies retain exact historical bytes. A POSIX continuation may require a separately bound line-ending conversion in a new working copy; that is a new source identity, not verification of unchanged historical bytes.

## 1. What was explored

| Workstream | What was achieved or observed | Actual disposition |
|---|---|---|
| Independent device scheduling | Isolated persistent workers, identity/lease/output ownership, recovery, retargeting and prep/SfM/geometry/train/GUI scenarios within a scoped acceptance | Useful independent-job orchestration; not cooperative single-model training or a throughput qualification |
| Distributed dataset preparation | Local/two-host sealed work scenarios; bounded worker/producer investigation | Combined performance unqualified; descriptor stall, reconstruction/order and recovery/geometry gaps retained |
| SfM/BA and capture producer | Feature-size fallback and reconstruction investigations, bounded Schur/BA work and source normalization context | Producer history explains source/data changes; it is not training-speed evidence |
| M0 and independent jobs | Roughly 2× independent-job throughput in retained cases; quality targets not met by tested X4 arms | No single-training comparable-quality gain |
| B1/B2 spatial ownership | Real ownership, serialization, recovery, checkpoint and view-policy work; short cold/reuse complete-wall gains | Quality/recovered-state qualification failed; causal divergence remained unresolved |
| O1/G1/G2/G3 | Exact dense/replica and dirty-block/communication analyses; bounded correctness and measured exchange/latency work | Tested G1 paths slower; O1 not admitted; conditional successors are not completed results |
| Raster-only / PPISP / strips | Tail/operator timing, transport analyses, gradient proofs and real strip loops | Fast operator ≠ end-to-end gain; tested old strip loop and NVIDIA fixed screen lost; validator comparison was mixed/unqualified |
| RGB-grid, camera batch-two, raw camera/row | Actual short screens and partial quality comparisons | Slow or mixed; batch-two changes update semantics; no qualified fresh-30k endpoint |
| Spatial attribution / compact camera / shared host | Design/implementation preparation | Spatial attribution failed build; other named alternatives remained unmeasured |
| Replicated world C0–W5 | Compatibility, consumer routing, native/source-state oracles, world-gradient reduction, topology/checkpoint/resume and bounded multi-update proofs | Real bounded correctness milestones, not whole-job performance/quality qualification |
| W6 | Frozen six-arm matched latency screen | All three candidate pairs and late windows lost |
| H100-labelled compensation | Unequal-cut numerical proofs and detailed Windows helper/accounting/notification work | Retired after incomplete H2/forced cleanup; no comparative World timing answer. “H100” denotes the **100-W experiment**, not a GPU model |
| Native raster R1 / SSIM / grid | Read-only raster-tail dependency analysis; identification of later native operator families | R1 proposal unimplemented; no validated or measured optimization |
| Full-wall measurement / storage / CPU readiness | Native measurement preparation, config proofs, source footprint and process-boundary work, several real diagnostic fixtures | Required downstream audit/qualification never passed; latest source admission blocked and closed |
| New autonomous master | Reviewed exact/changed-objective portfolio, quality/statistical/resource contract and reduced-assurance CPU boundary | Planning and partial source proof only; no master GPU work, calibration or confirmation |

The [portfolio chapter](training-investigation/portfolio-history.md) contains the detailed numbers, chronology, negative controls, named failures and evidence limits. Full snapshots retain details too large for a summary table.

## 2. Results that must travel with the source

1. **Independent throughput is not single-job speedup.** The ~1.97–2.01× cases run separate jobs. They do not satisfy the central training objective.
2. **Short wall savings did not survive quality gates.** B2 reported 17.11% cold / 41.85% reuse complete-wall reductions in a small 1200-exposure experiment, but later raw/color-corrected quality deficits and recovered-state failures withheld release. More views improved quality while increasing work; that was not a speed qualification.
3. **Lighter settings are not optimizations of the native contract.** Frozen-single controls explain why an apparent two-device advantage cannot be attributed to distribution.
4. **Correct gradient seams are necessary but insufficient.** Strip and replicated-world proofs do not establish multi-step optimizer/topology/checkpoint equivalence, full-job wall or final quality by themselves.
5. **W6 is a real scoped negative.** Improvements were **−24.385%, −14.509%, −12.181%** under its frozen continuous 24-interval estimator. It rejects that tested configuration, not every exact partition architecture.
6. **H100 is incomplete, not a valid negative timing comparison.** NativeA completed 32 updates/one checkpoint; World1472 was interrupted, World1280/NativeB and H3 were unrun. Corrected cumulative completed-update accounting is **64–73**, not the preserved erroneous exact 41 or a newly invented exact 64.
7. **Historical process uncertainty stays unknown.** Fixture evidence explains possible console helpers but does not identify r2's historical third process. Missing notification causes and the RADAR target/cause were not proved. Forced cleanup is retained, not normalized into success.
8. **Latest CPU tests are not lifecycle qualification.** Nineteen covering serialization witnesses and four production-function compound-error cases passed; the required actual ten-case/22-identity graph did not run.
9. **Unspent resources are not permission.** The latest closed master has 1680 seconds unspent readiness reservation and zero GPU-hours used. Exhausted corrections and closed authority still block execution.
10. **No publication or smoke check here upgrades scientific evidence.** Offline package verification proves the handoff's bytes and restoration behavior, not a native build or an accepted experiment.

## 3. Which source this report preserves

Two divergent workspaces existed. Keeping only either HEAD would lose material work:

| Role | Bound revision / state |
|---|---|
| Report checkout | Branch `continue/device-job-scheduling-headless`, HEAD **`5d60cf7dffac7850b9f6d99076e075a0d7284de1`**, three commits ahead of its then-observed tracking ref |
| Investigation checkout | Branch `continue/nvidia-vulkan-strip-proof`, HEAD **`18be06c56239e986e4009775f1aa082d5e6a099b`**, **63 modified / 7 untracked / 0 staged** at inventory |
| Dirty tracked delta at investigation HEAD | Git reported **12,266 insertions / 1,436 deletions across 63 files**; source plus documentation, not all executable code |
| Materialized investigation versus report base | Git reported **1584 changed files / 281,070 insertions / 92,107 deletions** before source-only selection. This includes committed-base/upstream differences, not just local experiments |
| Report checkout's original edits | Base-relative replacement of `reference/python/README.md`; additions of the camera-parallel gate and `reference/python/quality_gate.py`. Preserved separately. Original per-path trackedness is not asserted by the packaging manifest |

No observed remote-tracking ref contained the investigation HEAD. Consequently, “fetch that commit and apply the dirty diff” was not a self-contained handoff. The exact native/build-input overlay is relative to **5d60cf7…**, the known ancestor base of the report branch. It captures the materialized later source, not merely the 63-file delta.

The overlay deliberately excludes policy files, historical Markdown and private runtime payloads. Policies remain the receiving repository's authority; relevant historical docs are separately exported. Do not apply a whole old worktree over a current checkout or merge its stale policy. Reconstruction is into an explicitly fresh destination with base/hash/path validation; see the tool's receiving instructions.

### Source ownership map for continued investigation

Paths below refer to the reconstructed investigation tree; they are not a claim that every file exists at the report checkout's base revision.

| Area | Principal files / seam | Risk that must remain visible |
|---|---|---|
| Ordinary driver and timing | `src/app/TrainerCore.*`, `TrainPerfLog.h`, CLI `main.cpp` | Whole-job endpoint differs from training-time/step logs; sampler/config/evaluation/publication semantics |
| Worker transport and orchestration | `src/app/B1Group.*`, `ImageStripExecutor.*`, `RgbGridVjpExecutor.*`, `Subprocess.*`, CLI `worker_main.cpp` | Source/protocol/owner identities, STOP/stdin/exit closure, helper processes and no escaping descendants |
| Engine integration | `src/engine/EngineB1.cpp`, `EngineTrainStep.cpp`, `EngineForward.cpp`, `EngineLoss.cpp`, `EngineOptim.cpp`, `EngineDensify.cpp`, `EngineCheckpoint.cpp` | Single authority update, reduction normalization, global IDs, optimizer/topology and singleton/reset rules |
| Vulkan consumers | `B1Ownership`, `FPBO`, `ImageStrip`, `PerPixelLoss`, `Bilagrid`, `Densify`, branch readout and related shaders | Native consumed adjoints, formats, masks, PPISP/blur, ABI/barriers, pool alias lifetimes and dispatch limits |
| Dataset/checkpoint state | `src/data/DataManager.*`, `src/checkpoint/Adapt.*`, `Resume.*` | Camera population/order, deterministic assumptions, layout adaptation and full-state resume |
| Existing proof seams | `src/backend/tests/engine/`, loss/pixel/raster tests, Vulkan runtime smoke | Bounded proofs differ from production; missing finite/oracle coverage must not become a false PASS |
| Generated interfaces | `tools/codegen/generate_headers.py`, generated declarations/API | Edit generator inputs, regenerate through repository workflow; do not hand-patch generated output |
| Private readiness helpers | Archived inert supervisor/parent/regressions, `owned_job` and observer renderings | Host-bound, closed and partly redacted; not portable executable authority or a production dependency |

The later upstream reconciliation and its base differences are part of source recovery, not evidence that all 1584 changed files were authored for this experiment. Native source is preserved for inspection, not promoted as shipping-qualified code.

## 4. Scientific contract if work is separately reopened

The latest master's accepted future contract is preserved to prevent fresh-host drift, not to activate it:

- Native reference: **fresh 30,000 updates**, **1M capacity**, full objective/precision, active appearance/topology, original initialization 42; ordinary changing-camera asynchronous sampling and production-intent **1104 views / the same 108 held-out identities**.
- The serialized **1083-camera** model and historical 975/108 split must be reconciled with that population/order before using either. Do not silently choose the convenient dataset.
- Eight native calibration arms: four seed-matched native/native pairs, all **15 checkpoints** and **112 nonfinal evaluations**. Componentwise eight-final-output means define the absolute target; every calibration arm must itself pass the target.
- Six full-precision raw/CC metrics, aggregates **and every held-out view**. Mean loss margins: PSNR ≤0.1 dB, SSIM ≤0.002, relative L1 increase ≤1%. Per-view: ≤0.5 dB, ≤0.01, ≤5%. No cancellation, missing/nonfinite observations or epsilon substitution at native L1 zero.
- Mathematical exactness is separate from quality: preserve the native objective/ownership/update; applicable RGB/last-ID exactness, appearance/loss max-absolute ≤1e−6 and relative RMS ≤1e−3; raster max-absolute ≤1e−4 + 1e−4 × reference L2 and relative RMS ≤5e−4, with exact-zero handling. Declare domains/applicability prospectively.
- Time-to-quality is elapsed time to the **first production-available qualifying checkpoint** on the frozen grid; no interpolation or retrospective selection. Full-contract wall includes preprocessing/cache/startup, the complete schedule, save/publication, final evaluation/LPIPS and process/writer closure.
- At most one confirmation candidate/packet; smallest fully fundable **n=2–8** under the frozen joint-power model. One-sided 95% paired-log upper bound **TtQ ratio ≤0.85** and **full-wall ratio ≤1.00**. An exact-method claim of 15% whole-job wall saving additionally needs **wall upper bound ≤0.85**.
- Screening seeds 2001–2096 and fresh confirmation seeds 3001–3008 are prospectively assigned; calibration seeds 1001–1004 have two repeats each. No screening/confirmation mixing, replacement pairs, optional stopping or retrospective model repair.
- A/B exact families, C camera-batch-two, E auxiliary production offload and D analysis-only are distinct. C changes optimizer trajectory; E is not synchronous distributed training; D implementation/experiments were not admitted.

The older camera preregistration and `quality_gate.py` used a different range/floor/per-view-fraction rule and still said **preflight pending**. It is retained as history, not silently installed as the master's rule. Historical producer 5% screening targets and the master's 15% qualification target likewise remain separate.

Repository policy, amended 2026-11-02, deprecates only CUDA; Vulkan is supported on every vendor, NVIDIA included. No old hardware/software permission, budget or admission survives merely because a packet is copied.

## 5. Fresh-pull continuation procedure

1. **Publish the complete report packet first.** The owner must include both report chapters, tools, archives and manifests—not only this overview. No upstream/origin push is authorized by the report task itself.
2. **Pull that exact published revision on the receiving host.** Record its commit and current repository policy. Do not rely on private local worktree paths, mapped archive letters or a remotely unavailable historical commit.
3. **Verify the packet offline.** Follow [source/README.md](training-investigation/source/README.md) and verify original-versus-derived inventories. Do not execute archived `.py.txt` helpers or old commands embedded in historical notes.
4. **Reconstruct the exact investigation source into a new destination**, using the bound report base and overlay checks. Keep the receiving checkout, policy and any user edits untouched. The separate report-edit overlay is an inspection/recovery artifact, not an instruction to combine incompatible trees.
5. **Read both report chapters and the latest master ledger before proposing work.** Current blockers are physical metadata admission, the exhausted counter/admission defect, and unrun CPU/A0 gates—not an unexplained GPU performance regression waiting for a retry.
6. **Provision missing assets only under fresh authority and applicable licences.** Bind image/model inventories, native checkpoint/config/schema if retained evidence is reused, evaluator model heads, complete toolchain and new device/driver identities. No models/credentials/dataset mounts are supplied by this report.
7. **Obtain explicit owner disposition before changing closed readiness source or running a campaign.** A real prospective physical bound and honest counter/lifecycle handling are required. Do not freeze completed corrections at one, rename a draft, waive metadata or substitute free-space sampling.
8. **Qualify the new platform/context.** Windows job objects, ancestor ownership, process/helper behavior and allocation units are host facts, not portable constants. A Linux host needs separately reviewed containment equivalence, not a superficial API translation.
9. **Only after admission, pass complete CPU qualification and the distinct full A0 audit**, preserving original cases, scientific acceptance, accounting and failure history. Native build/hardware/scientific work remains downstream and needs its own current authority. Use repository development build entrypoints, not archived binaries.
10. **Rebind rather than reuse outcomes.** No new host inherits old monitor continuity, disk floor, reservation, RNG trajectory, device role, process identity, build qualification or scientific equivalence. Preserve all failed arms when deciding what evidence can be adopted.

The read-only receiving commands use standard-library Python. Source recovery also requires **Git 2.49+** with `--no-lazy-fetch` and the required base objects already local; missing objects/unsupported controls fail closed rather than fetching:

```sh
python tools/export_investigation_history.py --verify-only --output docs/notes/training-investigation
python tools/investigation_source_snapshot.py verify --manifest docs/notes/training-investigation/provenance/source-manifest.json --base-repo . --overlay investigation
```

The first command checks only derived export bytes/inventory, not original seals. The second checks source/archive/base bindings. The restoration command and the alternative report-edit overlay procedure are in [source recovery](training-investigation/source/README.md).

### External prerequisites not made portable by a source archive

| Prerequisite | Required disposition |
|---|---|
| Scientific images / sparse model / held-out ordering | Supply independently, verify approved inventories; retained ds1104 inventory described **2213 files / 2,087,203,544 B**. Reconcile the 1083/1104 discrepancy before a run. Private images/capture names are intentionally absent. |
| Full configuration and checkpoint provenance | Restore the correct fresh-job typed argument vector; diagnostic checkpoint/state/PLY are external and not a fresh-training substitute. Redacted path fields need newly bound approved assets. |
| Evaluator weights | AlexNet, VGG16 and two LPIPS heads under their applicable source/licence terms. Cached existence and `SS_NO_AUTO_FETCH=1` do not prove runtime-load completeness. No weights are bundled. |
| Toolchain / build products | Historical records named MSVC 14.44.35207 and Vulkan SDK 1.4.363.0; a different short-run record named Slang 2026.12.0.1. These are observations, not one demonstrated complete toolchain closure. Generated SPIR-V/build metadata/native binaries must be rebuilt and bound when authorized. |
| Original private immutable receipts | Derived exports retain original SHA identifiers but cannot reconstruct redacted secrets byte-for-byte. Originals or a newly approved equivalence process are needed if an acceptance gate requires the exact original seal. |
| Other-host/archive raw runs and captures | Not fabricated or transitively fetched. Read exclusions/external references; scientific reuse requires the actual raw metrics/payload and source/config/device/time bindings, not this summary alone. |
| Owner/accounting/authority | Closed ledgers and original calendar remain. No host-change reset of engineering, correction or confirmation limits; any new grant must be explicit. |

## 6. What this report verifies—and does not

The report's package verification record is [verification.json](training-investigation/provenance/verification.json). It records the actual final offline integrity, privacy/link and fresh-destination reconstruction checks. This is the evidence destination for report delivery, not a campaign receipt.

Exercised on Windows with Python 3.14.8 and Git 2.56.0.windows.2:

- Restored both overlays into fresh disposable destinations; rehashed **1,804 selected investigation files** and all three original report-edit files, and checked all **75 deletions**.
- Verified all **3,536 derived evidence payloads**, **3,633 original-source bindings** and **62,310,515 exported payload bytes** against their manifest.
- Checked **51 authored Markdown links**, decoded evidence strings/encoded identity fields, and every **1,796 source ZIP members** for the stated privacy patterns.
- Exercised existing-destination preservation; traversal, duplicate/case, symlink, wrong-base and corruption refusals; merged directory/file alias rejection; actual replacement-ref suppression; and a missing-promisor-object fixture with **zero Git child-start trace events**.
- Removed the disposable reconstruction/Git fixtures. No Spirula native build, scientific test, dataset/model load, hardware query or GPU execution was performed.

Security review repaired three source-recovery and three evidence-export findings, with no remaining findings in the re-reviewed seams. This is bounded review and pattern-based privacy checking, not proof against every possible secret. Initial smoke-fixture and scanner failures are retained in the verification record rather than recast as production failures or omitted.

The report does **not** certify a native compile, GUI behavior, training run, numerical tolerance, supported GPU lane, external dataset/model load or physical runtime admission. Historical test statements are attributed to archived records. Source reconstruction preserves inspectable implementation; it does not legalize the old runner or make the blocked campaign ready.

```text
Execution handoff
Goal: Recover and understand the complete retained training/multi-GPU investigation from a published fresh pull; active historical phase is closed M0 readiness, not M1 training.
Done when: Packet hashes and source reconstruction verify; all explored avenues/failures and external prerequisites remain visible; any future execution begins only from a separately authorized and qualified new-host context.
Authority and boundaries: Report/source/evidence packaging, documentary inspection and offline source restoration only. No commit/push, old activation replay, correction reset, native/build/hardware/GPU run or host change is authorized here.
Prerequisites: Owner publication of the complete packet; base commit objects; independently supplied licensed/hash-bound assets and current authority for any later runtime work.
Stop/escalate when: A package binding fails, required external evidence is absent, a secret would be distributed, history is reclassified, or execution depends on an invented physical/identity/counter equivalence.
Readiness: Portable report/source recovery ready after the recorded package checks and owner publication. Campaign runtime NOT READY; CPU/A0 not admitted, M1 not ready, no qualified speedup.
```
