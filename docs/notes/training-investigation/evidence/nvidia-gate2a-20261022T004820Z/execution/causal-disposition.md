# Gate 2a causal trace disposition

## Decision

Completed the approved one-native32 / one-strip32 trace pair. The best-supported next narrow investigation is CPU finite-result classification throughput, preserving every validation/refusal rule. Do not implement loss fusion or delete validation on the basis of aggregate intervals. Fusion remains a possible scheduling candidate, not disproved: batching could change producer overlap and arrival skew, which simple round-trip deletion does not model.

## Executed evidence

One instrumented Windows Vulkan headless dev build passed, then one CPU-only bounded trace check passed. An initial dev-script invocation failed the comment budget before compilation; the comment was shortened, and failed evidence retained. The CPU check covered real executor/runner record writers, record/policy overflow, nonmonotonic timestamps and missing trailer. It did not exercise cross-process ordering; the actual strip artifacts did.

Both source arms exited0, completed10000→10032 with unchanged horizon30000, input8472880², stagedPPISP, fresh independent source restores, same source/config/decodedRGB identities and full native endpoints. Current camera/optimizer/appearance/topology unchanged. No SS_PROFILE, newGPUfences, algorithms, transport, cut or default changes. NVIDIA Vulkan only, CUDA forbidden.

Both traces accepted structurally/causally: common QPCfrequency10000000Hz,1920authority+1408worker records, no dropped/overflow/nonmonotonic/incomplete records,288cross-process ordering checks. Every arm recorded32valid raster-policy metadata rows. Native and strip actual macro_log2 sequences matched:3updates1–12,2updates13–18,3updates19–32. This resolves policy matching for THIS trace pair; it does not retroactively establish the missing native policy in Gate0.

Instrumented block ms/update: native209.02585/224.3785; strip264.3913917/228.9451833 for9–20/21–32. These are trace-mode observations, not a fresh uninstrumented speed baseline. Native changed direction relative to Gate0 and strip blocks still evolved. One pair cannot establish repeatability, steady state, causality of timing variation, quality or full-update equivalence.

## Exposed host enclosures, updates21–32 medians

Authority pre-merge validation enclosures25.70145ms; upload/merge/check enqueue enclosures0.0995ms; final merge/error-readback fence3.42595ms; shared-output copy2.2255ms; entire post-receipt join31.47905ms. The first validation enclosure also includes remote-result sizing, invalid-flag sizing and zero enqueue. It is NOT a pure validator benchmark. Subsequent validation gaps wrap the actual host finite loops and control flow.

Worker result validation25.5497ms follows completedD2H2.838ms, then result shared-copy2.2542ms. The worker complete publication led authority final pixel-stop return by2.0845ms median; authority final-notification wait0.00435ms. Worker validation therefore largely overlapped authority work in these samples. Do not sum parent+worker validation as51ms of removable latency.

Authority snapshot-to-frame-publication16.5015ms includes shared input copy5.3928ms (nested). Worker receipt-to-upload-ready13.26535ms already overlaps authority pixels. Postjoin-tofinish32.9451ms includes authority-only optimizer/appearance/topology/finish dependencies; not an isolated GPU-kernel interval.

## Collective causality

Three phase payloads:368640bytes,4bytes,184320bytes. Joint enclosures from BOTH host statistics ready until BOTH summed uploads complete:1.05655/0.1614/0.5674ms medians. These are observed protocol-release envelopes, not guaranteed savings or a hard bound on a rescheduled fused algorithm.

Phase1: authority statistics ready7.68455ms before worker publication; authority wait7.70135ms. Phase2: authority ready9.0774ms after worker publication; worker publish→sumreceipt9.09975ms. Phase3: authority ready1.33675ms late; worker wait1.6556ms. Arrival direction alternates, so a single global cut inference from aggregate129ms/79ms GPU durations is unsupported. Stop/drain envelopes also include useful pending work and queue/submission effects.

The aggregate collective intervals contained substantial dependency skew rather than only fixed transport overhead. Fusion may remove a round or improve overlap of independent scale production; current evidence does not price its retained scratch, packing, later normalization/readout, or changed scheduling. It is not the first code change justified merely by its old13ms aggregate median.

## Next bounded candidate (not implemented/approved)

First measure the existing host finite classifier against a bulk, non-short-circuit classification using existing q_finite in core/Tensor.h1189–1192. That classifier is host-callable and uses the IEEE exponent bits. One accumulated invalid flag and one final failure branch could remove per-element std::isfinite/failure branching while retaining all-element validation. This is a hypothesis about generated MSVC code and throughput, not a measured saving.

Require a CPU-only actual-helper probe before any source training: zeros/signedzeros, normal/subnormal limits, maxfinite, positive/negativeinfinity and quiet/signalingNaNs including tail placements; compare classification to the current contract. Reuse existing helper/math, no SIMD portability dependency or duplicate validator implementation. Include small statistic buffers and current~34.6MB result buffers. Declare repetitions/buffer identities before measuring; do not train just to collect them.

Only a demonstrably faster semantically identical validator justifies a separate Gate2b implementation and native/current-strip/optimized-strip comparison with unchanged numerical/lifecycle gates. No corruption checks may be removed or weakened. CPU validation improvement alone is not assured to close the historical38ms second-block gap; worker improvement may be hidden, and run variability remains large. Do not claim that deleting this enclosure would deliver the measured savings of a real implementation.

## Preservation and restoration

Instrumented source/exact binaries, CPUcheck artifacts, per-arm full logs/exitcodes/JSONL, QPC files, telemetry, policy metadata, full10032endpoints and causal-analysis.json are retained. Python analysis initially expected a trailer named causal_trace_trailer; actual schema uses causal_trace_end. The parser was corrected without rerunning training. Source restoration was guarded against intervening changes and restored exact pre-trace hashes; restoration build result is recorded separately. No extra arms, profiles, sweeps, quality campaign, commit/push/PR.

## Closure

Restored Vulkan dev build exit0. Executor/runner source hashes exactly match the pre-trace baselines. Rebuilt g1 executable SHA25635690f42a7f858a38282018004a28441305be7e9d9f641f08b38ea600cd5abb1; this differs from the earlier binary identity and has not received an extra GPU run. At2026-10-22T01:14:39UTC no spirula/g1_native_proof processes remained and build/output storage had97.32GiB free. Four temporary runnable scripts were preserved byte-for-byte as executed-text evidence and removed; all logs, sources, binaries, endpoints and failed attempts remain. The unintegrated worktree remains in place. Public path-free disposition is in the existing execution plan's Gate2a result section. restoration-and-cleanup.json is the closure evidence index.
