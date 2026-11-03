# M0 launcher provenance discovery

Scope: user-approved bounded documentary investigation only. No fixture, job-handle acquisition, audit change, hardware query or containment operation. Historical activation remains closed. This document records observations, not runtime admission.

## Evidence bindings

- Historical activation `multi-gpu-master-20261031-183111-activation.json`: SHA256 d494a9aaf272dea7c9ac5936e033c626e721f53cc0d54739af6f9e9f91d010a6.
- Historical owner observation `multi-gpu-master-20261031-183111-owner-observation.json`: SHA256 7f763eba51872f0333c4caf930aac333cd968710f0820ace37b97e67a8294d17.
- Historical close `multi-gpu-master-20261031-183111-close.json`: SHA256 00d99cc0fca86c1f6fcdf1b07a24fc2dffe97a1a03048cdf99ca1dfa000237cd.
- Readiness source worksheet `multi-gpu-master-20261031-183111-readiness/source-proof-worksheet.txt`: SHA256 06b414855829dacc5669296e7a19381be6b3a413f6008ad91a031adf98847894.
- Paseo creation `<HOST_PATH>`: SHA256 a596c8b7f7f712009e753675b780fd040c785e5626ccf6e79a037bd7c1b90fb0.
- OMP log `<HOST_PATH>`: SHA256 40c88d2aa80becedd753b20dd89c1bc8e447211b85f3820d705ed4aec1b92cc0.
- Installed `<HOST_PATH> Files/Paseo/resources/app.asar`: SHA256 5ff1e7ecf7f92087d8f4e4d23ca206b780a2f4aa29d4c1bde831218ec1111896, observed now; no proof these exact bytes executed in the historical session. Indexed metadata identifies @getpaseo/desktop, server and plugin versions 0.14.0.

## Observed process/session evidence

The creation receipt lines 3-33 and 83-92 maps Paseo agent <IDENTITY> to OMP session <IDENTITY>. Its nativeHandle is a session-file path, not a Windows process/job handle. That session header and OMP log lines 1-6 corroborate the session and PID-5612 logging. Log line 62 records session disposal, not OS process closure. The separate owner observation records historical Eval PID 3848 and OMP PID 5612 creation timestamps, executable hashes and one parent relation. Historical close records both in some job; handles were closed. None of these facts establishes a job hierarchy or operational ownership.

The matching current Paseo agent record `<HOST_PATH>` lines 1-45 maps the same session but is mutable and provides no job identity/assignment/root. `<HOST_PATH>` and `daemon.log.txt` were searched for the session, agent and PID; no target-linked process creation or job provenance was found. This is scoped absence, not proof no record exists elsewhere. `<HOST_PATH> Files/OMP/` lists an executable and backup but no source or build provenance.

## Installed source, not historical execution proof

The normal ASAR reader failed on an unrelated oversized member. A read-only member-selective parser read the ASAR header and individual members without executing source or extracting files; the reader problem was reported through xd://report_issue. The current archive's `/node_modules/@getpaseo/server/dist/server/server/agent/providers/omp/agent.js:365-373` creates an OmpCliRuntime; `omp/cli-runtime.js:16-47` constructs launch and JsonlRpcProcess, with an optional injected spawn; `omp/runtime.js:1-26` permits command replacement. `providers/jsonl-rpc-process.js:20-27,56` uses spawnProcess with piped stdio. `dist/server/utils/spawn.js:1-13` delegates to plugin spawn. `/node_modules/@getpaseo/plugin/dist/server/process.js:9-31` delegates to Node child_process.spawn, selects a Windows shell for command scripts or an extensionless command without a path unless overridden, and sets windowsHide. These specific source paths show possible launch behavior and do not by themselves prove which overrides, executable or flags were used in the historical session. They expose no durable complete job-chain provenance in these inspected seams; no claim is made about uninspected dependencies or ancestor processes.

## Evidence gaps and branches

- Historical actual creator and its complete creation/assignment chain: UNKNOWN; retain source/log distinction.
- Every enclosing job's object identity, parent relation, operation history, stable root, operational owner, mutators, limits, accounting domain, monitoring and handle-lifetime contract: UNKNOWN. Process parent graph and job nesting are different.
- Current installed OMP binary's source/build binding and actual historical module/source identity: UNKNOWN.
- Existing records do not prove a new session has an evidenced root, continuous custody or independent observer. A newly instrumented bootstrap would require an explicit owner-authorized session/process change and creation-bound evidence; it cannot repair the old historical closure.

Outer-boundary alternative preliminary invariant matrix: boundary/ancestor effects UNKNOWN; all-child inclusion UNKNOWN; subtree accounting versus shared ancestors UNKNOWN; effective combined limits UNKNOWN; observer survival outside a common kill domain UNKNOWN; owner and handle lifetime UNKNOWN; current-session attestation UNKNOWN. No identified owner attests these conditions and no independent observer contract is established. It is not an admissible equivalent contract. A material design, mandatory Astra/Opus review, explicit owner amendment, renewed authority and actual proofs would be needed before adopting it; this finding does not propose a waiver.

Disposition: no provenance route admitted. Obtain existing launcher/supervising-owner construction history, an evidenced complete root, queryable identities and the operational accounting/termination/stability contract, or a separately authorized concrete future-boundary design with explicit residual-risk review. Source/fit, complete CPU/compound tests and A0 remain unqualified. PID 14580 remains UNKNOWN. No performance claim follows.
