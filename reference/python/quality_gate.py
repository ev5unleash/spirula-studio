#!/usr/bin/env python3
"""Score a candidate training arm against native repeats from their metrics.json.

Usage:
  quality_gate.py --native N1/metrics.json N2/... --candidate C1/metrics.json C2/...
                  [--json out.json]

Exit 0 pass, 1 fail, 2 bad input. Every constant of the rule is in RULE below;
the rule is fixed before the runs are launched and never widened after one.
"""
import argparse
import json
import statistics
import sys

METRICS = ("psnr", "ssim", "l1", "cc_psnr", "cc_ssim", "cc_l1")
HIGHER_BETTER = {"psnr": True, "ssim": True, "l1": False,
                 "cc_psnr": True, "cc_ssim": True, "cc_l1": False}

# A fourth native repeat must pass this rule. The retired worst-of-three
# zero-tolerance rule failed one on ~20% of aggregate checks by construction,
# and a native range of 0.005 dB made a 0.01 dB loss a failure.
RULE = {
    # Aggregate: candidate median-of-run-means may trail the native
    # median-of-run-means by at most max(native run-mean range, floor).
    "aggregate_floor": {"psnr": 0.10, "ssim": 0.003, "l1": 0.001,
                        "cc_psnr": 0.10, "cc_ssim": 0.003, "cc_l1": 0.001},
    # Per view: a view regresses when the candidate median trails the native
    # median by more than max(that view's native range, floor).
    "view_floor": {"psnr": 0.25, "ssim": 0.005, "l1": 0.002,
                   "cc_psnr": 0.25, "cc_ssim": 0.005, "cc_l1": 0.002},
    # At most this fraction of views may regress, per metric.
    "view_fraction_max": 0.10,
    # A single view this much worse in raw PSNR is a product failure.
    "worst_view_psnr_db": -3.0,
}


def load(path):
    with open(path, "r", encoding="utf-8") as f:
        d = json.load(f)
    missing = [m for m in METRICS if m not in d or not isinstance(d[m], list)]
    if missing:
        raise SystemExit(f"{path}: missing per-image lists {missing}")
    return d


def worse_by(metric, cand, ref):
    """Positive when cand is worse than ref, in the metric's own units."""
    return (ref - cand) if HIGHER_BETTER[metric] else (cand - ref)


def view_regressions(metric, cand_runs, ref_runs, n_views):
    """Count views where median(cand) trails median(ref) beyond the ref range."""
    floor = RULE["view_floor"][metric]
    count = 0
    worst = 0.0
    for v in range(n_views):
        c = statistics.median(r[metric][v] for r in cand_runs)
        refs = [r[metric][v] for r in ref_runs]
        tol = max(max(refs) - min(refs), floor)
        w = worse_by(metric, c, statistics.median(refs))
        worst = max(worst, w)
        if w > tol:
            count += 1
    return count, worst


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--native", nargs="+", required=True)
    ap.add_argument("--candidate", nargs="+", required=True)
    ap.add_argument("--json", help="write the full summary here")
    a = ap.parse_args()
    if len(a.native) < 3 or len(a.candidate) < 3:
        sys.exit("need at least three native and three candidate repeats")

    native = [load(p) for p in a.native]
    cand = [load(p) for p in a.candidate]
    n_views = len(native[0]["psnr"])
    for d, p in zip(native + cand, a.native + a.candidate):
        if any(len(d[m]) != n_views for m in METRICS):
            sys.exit(f"{p}: view count differs from {a.native[0]} ({n_views})")

    summary = {"rule": RULE, "n_views": n_views, "aggregate": {}, "views": {},
               "training_time_s": {
                   "native": [d.get("training_time") for d in native],
                   "candidate": [d.get("training_time") for d in cand]}}
    failures = []

    print(f"views: {n_views}   native repeats: {len(native)}   candidate repeats: {len(cand)}\n")
    print("| metric | native median of run means | native range | candidate | worse by | result |")
    print("|---|---:|---:|---:|---:|---|")
    for m in METRICS:
        nm = [statistics.fmean(d[m]) for d in native]
        cm = [statistics.fmean(d[m]) for d in cand]
        ref, rng = statistics.median(nm), max(nm) - min(nm)
        tol = max(rng, RULE["aggregate_floor"][m])
        c = statistics.median(cm)
        w = worse_by(m, c, ref)
        ok = w <= tol
        summary["aggregate"][m] = {"native_median": ref, "native_range": rng, "tolerance": tol,
                                   "candidate_median": c, "worse_by": w, "pass": ok}
        if not ok:
            failures.append(f"aggregate {m}: worse by {w:.6g} > tolerance {tol:.6g}")
        print(f"| {m} | {ref:.6f} | {rng:.6f} | {c:.6f} | {w:+.6f} | {'pass' if ok else 'FAIL'} |")

    print("\n| metric | candidate regressing views | allowed | worst view | result |")
    print("|---|---:|---:|---:|---|")
    for m in METRICS:
        count, worst = view_regressions(m, cand, native, n_views)
        frac = count / n_views
        ok = frac <= RULE["view_fraction_max"]
        if not ok:
            failures.append(f"views {m}: {count}/{n_views} regress ({frac:.1%}) > {RULE['view_fraction_max']:.0%}")
        if m == "psnr" and -worst < RULE["worst_view_psnr_db"]:
            ok = False
            failures.append(f"worst view raw psnr {-worst:.3f} dB < {RULE['worst_view_psnr_db']} dB")
        summary["views"][m] = {"regressing": count, "fraction": frac,
                               "worst_view_worse_by": worst, "pass": ok}
        print(f"| {m} | {count}/{n_views} ({frac:.1%}) | {RULE['view_fraction_max']:.0%} | "
              f"{-worst:+.4f} | {'pass' if ok else 'FAIL'} |")

    summary["failures"] = failures
    summary["pass"] = not failures
    tt = summary["training_time_s"]
    print(f"\ntraining_time_s (informational): native {tt['native']}  candidate {tt['candidate']}")
    print("\nRESULT:", "PASS" if not failures else "FAIL")
    for f_ in failures:
        print("  -", f_)
    if a.json:
        with open(a.json, "w", encoding="utf-8") as f:
            json.dump(summary, f, indent=2)
    sys.exit(0 if not failures else 1)


if __name__ == "__main__":
    main()
