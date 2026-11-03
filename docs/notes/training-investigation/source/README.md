# Historical source reconstruction

These archives preserve source for inspection and preparation, **not a working, qualified training configuration**. Native remains the default. Repository policy, amended 2026-11-02, deprecates only CUDA; Vulkan on any vendor, NVIDIA included, is supported. No historical approval, CPU readiness, A0/M1 gate, process-boundary qualification, budget, or runtime admission transfers with this snapshot. No qualified whole-job training speedup was established.

## Required base and exactness

A receiving repository must already contain commit `5d60cf7dffac7850b9f6d99076e075a0d7284de1`, tree `79a1202a0aa6ba1a08f05ad1d3825d9df3d6f3ee`. Export resolved this exact commit and tree locally in both repositories with read-only Git object commands. That proves local availability, not availability from every remote. The CLI makes no network requests. It fails if the base is absent or different; obtaining the approved repository/base is a separate prerequisite.

Use Git 2.49 or newer with support for the global `--no-lazy-fetch` option; unsupported Git options fail closed. Every Git invocation supplies `--no-lazy-fetch`, `--no-replace-objects`, `--no-optional-locks`, and `--no-pager`; sets `GIT_NO_LAZY_FETCH=1`, `GIT_NO_REPLACE_OBJECTS=1`, `GIT_ALLOW_PROTOCOL=` (empty allowlist), and `GIT_TERMINAL_PROMPT=0`; and overrides `protocol.allow=never`, `credential.helper=` and `core.fsmonitor=false`. These controls deny every transport (including local-file fetch), suppress credential/fsmonitor helpers and ignore replacement refs. Partial/promisor clones must already hold every needed object locally: missing objects cause refusal, never automatic fetching. This applies to all commands, including base proof, inventory and blob reads.

Do **not** fetch investigation HEAD `18be06c56239e986e4009775f1aa082d5e6a099b` as a reconstruction dependency: it is not advertised by the current remote-tracking refs. `investigation-overlay.zip` includes both committed differences from the required base to that HEAD and dirty/untracked source differences. It is not merely a patch against `18be`. Git history, bundles, and historical private documentation are not embedded.

The manifest records base Git blob IDs/SHA256/modes and exact result byte SHA256/modes, deletions, complete selected-source result inventory, original HEAD and dirty counts. Investigation dirty state was 63 tracked entries and seven untracked entries. Source bytes are not normalized or sanitized: even checkout CRLF differences are retained. Accordingly, many otherwise unchanged Git blobs appear as replacements. On POSIX, reconstructed executable flags are applied; Windows cannot enforce POSIX execution semantics.

Selected roots are `src`, `cmake`, `tools`, `viewer`, `reference`, `assets`, and `LICENSES`, plus the top-level native build scripts, CMake input, Python project input, license, and `.gitattributes`. Repository-owned fonts/UI assets and synthetic decoder fixtures are exact build/test inputs, not scientific datasets or generated native executables. Markdown/docs, policy/context, CI and historical protocol-output records are excluded. The manifest enumerates excluded paths; this is **source-only fidelity**, not the entire investigation worktree. Historical `docs/testing.md` belongs in the report's exported historical documentation, not in the executable-source overlay; use that snapshot for historical test semantics, not the base checkout's older document. Consult the main report's history inventory for its availability.

Privacy scanning fails on candidate personal paths, private evidence roots, UNC addresses, private-network literals and credential assignments rather than modifying executable bytes. Two explicit synthetic scanner exceptions are documented in the manifest: a constructed telemetry protobuf fixture's `10.00.14.27` in `src/sfm/tests/sfm_telemetry_test.cpp`, and the Unicode lexical regex in `tools/check_winmacro.py`. These are not observed host identities. Pattern scanning is not a general guarantee that arbitrary source text cannot contain a secret; receiving review remains required.

## Inspect and reconstruct

Run the utility from the fresh report checkout; replace the relative example paths with your own existing repository and an explicitly chosen **nonexistent** destination whose parent already exists:

```sh
python tools/investigation_source_snapshot.py verify --manifest docs/notes/training-investigation/provenance/source-manifest.json --base-repo . --overlay investigation
python tools/investigation_source_snapshot.py restore --manifest docs/notes/training-investigation/provenance/source-manifest.json --base-repo . --overlay investigation --destination ../investigation-inspection
```

`verify` binds the exact required base and checks ZIP hashes/sizes, member inventory, names, regular-file modes, result hashes, original blobs, deletions and full selected-source result inventory. Unsafe names, traversal, links, encrypted entries and duplicate/case-colliding ZIP names are refused. Before verification returns, it also validates the **single merged base-plus-overlay namespace**, including excluded base paths and every directory prefix: directory case aliases and file/directory collisions are refused even when only one conflicting path comes from the overlay. `restore` performs those checks before creating a fresh destination and repeats namespace validation on the materialized object inventory. It reads base Git object bytes, materializes a copy without `.git`, then applies the exact overlay and deletions there. It does not overwrite an existing destination or change the supplying repository. Base objects are used directly without replacement refs, checkout filters, hooks, export attributes or submodule initialization. No helper, builder, native executable or training process is invoked.

For an index/staged review, initialize your **new inspection copy** as a separate repository and stage the restored files only after inspecting them. The tool deliberately does not create a commit, modify a user's index, or activate any historical configuration. The explicit overlay is already applied in that fresh copy; do not apply it to a current development tree. Excluded documentation remains at base versions in the materialized copy and is not claimed to represent the investigation versions.

## Separate report-checkout edits

`report-checkout-overlay.zip` captures exactly the three preexisting report-checkout edits: `reference/python/README.md`, `reference/python/quality_gate.py`, and `docs/notes/multi-gpu-training-camera-parallel-gate.md`. Base-relative actions are one replacement and two additions. Original report Git dirty counts were not independently captured before concurrent report generation, so the manifest explicitly leaves those counts unavailable rather than treating generated-output counts as original provenance. It is an alternative overlay on the same required base, **not a second patch to apply over the investigation overlay**:

```sh
python tools/investigation_source_snapshot.py verify --manifest docs/notes/training-investigation/provenance/source-manifest.json --base-repo . --overlay report
python tools/investigation_source_snapshot.py restore --manifest docs/notes/training-investigation/provenance/source-manifest.json --base-repo . --overlay report --destination ../report-edits-inspection
```

## Archive bindings

| Archive | Bytes | ZIP files | SHA256 |
|---|---:|---:|---|
| `investigation-overlay.zip` | 9,999,220 | 1,793 | `c0281b074f5bd281ac0a150b8c7e0165b40bcf6f9a0c57f1063ac6a553d25e35` |
| `report-checkout-overlay.zip` | 7,658 | 3 | `b09fff9bbd1983a1de7f38acfca0886fbbe1f2ac1580756cadcd08794a7bcd53` |

Archive creation performed no build, test, lint, formatter, native run or restore rehearsal. Verification/reconstruction results, if subsequently exercised, are reported separately by the report integrator. Hash bindings detect accidental corruption; they are not a cryptographic signature or a substitute for trusting this report and its manifest.
