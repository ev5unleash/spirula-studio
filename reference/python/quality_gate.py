#!/usr/bin/env python3
"""Score a candidate training arm against native runs from their metrics.json.

Usage:
  quality_gate.py --native N1/metrics.json[@CARD] ... --candidate C1/metrics.json[@CARD] ...
                  [--expect-views 108] [--json out.json]

The rule is docs/notes/training-parallelization-execution-plan.md, "Ground rules":
validity, fixed primary margins on the mean of run means, the per-view secondary
rule and the noise guard. `@CARD` tags a run with its GPU for per-card
`training_time` ratios. Exit 0 PASS, 1 FAIL, 2 invalid input, 3 INCONCLUSIVE.
Standard library only.
"""
import argparse
import json
import math
import statistics
import sys

METRICS = ("psnr", "ssim", "l1", "cc_psnr", "cc_ssim", "cc_l1")
HIGHER_BETTER = {"psnr": True, "ssim": True, "l1": False,
                 "cc_psnr": True, "cc_ssim": True, "cc_l1": False}

# Fixed before the runs; any change needs the owner and a ledger entry.
RULE = {
    # Primary: candidate mean of run means vs native mean of run means.
    # Absolute margins, except L1 which may be at most native x (1 + rel).
    "primary_abs": {"psnr": 0.10, "cc_psnr": 0.10, "ssim": 0.002, "cc_ssim": 0.002},
    "primary_rel": {"l1": 0.01, "cc_l1": 0.01},
    # Secondary (Oct 21 gate): a view regresses when the candidate median trails
    # the native median by more than max(that view's native range, floor).
    "view_floor": {"psnr": 0.25, "ssim": 0.005, "l1": 0.002,
                   "cc_psnr": 0.25, "cc_ssim": 0.005, "cc_l1": 0.002},
    "view_fraction_max": 0.10,
    "worst_view_psnr_db": 3.0,
}


def worse_by(metric, cand, ref):
    """Positive when cand is worse than ref, in the metric's own units."""
    return (ref - cand) if HIGHER_BETTER[metric] else (cand - ref)


def primary_margin(metric, native_mean):
    if metric in RULE["primary_rel"]:
        return native_mean * RULE["primary_rel"][metric]
    return RULE["primary_abs"][metric]


def load(arg):
    path, _, card = arg.partition("@")
    with open(path, "r", encoding="utf-8") as f:
        d = json.load(f)
    return {"path": path, "card": card or None, "d": d}


def invalid_reasons(run, ref_views, expect_views):
    d, out = run["d"], []
    for m in METRICS:
        v = d.get(m)
        if not isinstance(v, list):
            out.append(f"missing per-view list {m}")
        elif len(v) != expect_views:
            out.append(f"{m} has {len(v)} views, expected {expect_views}")
        elif not all(isinstance(x, (int, float)) and math.isfinite(x) for x in v):
            out.append(f"{m} has a non-finite value")
    views = d.get("eval_views")
    if not isinstance(views, list) or len(views) != expect_views:
        out.append("eval_views missing or wrong length")
    elif views != ref_views:
        first = next(i for i, (a, b) in enumerate(zip(views, ref_views)) if a != b)
        out.append(f"eval_views differ from the first native run at index {first}")
    t = d.get("training_time")
    if not isinstance(t, (int, float)) or not math.isfinite(t):
        out.append("training_time missing or non-finite")
    return out


def view_regressions(metric, cand, native, n_views):
    floor = RULE["view_floor"][metric]
    count, worst = 0, -math.inf
    for v in range(n_views):
        c = statistics.median(r["d"][metric][v] for r in cand)
        refs = [r["d"][metric][v] for r in native]
        w = worse_by(metric, c, statistics.median(refs))
        worst = max(worst, w)
        if w > max(max(refs) - min(refs), floor):
            count += 1
    return count, worst


def timing(native, cand):
    by_card = {}
    for arm, runs in (("native", native), ("candidate", cand)):
        for r in runs:
            by_card.setdefault(r["card"], {"native": [], "candidate": []})[arm].append(
                r["d"]["training_time"])
    out = {}
    for card, t in by_card.items():
        row = {"native": t["native"], "candidate": t["candidate"]}
        if t["native"] and t["candidate"]:
            row["ratio"] = statistics.fmean(t["candidate"]) / statistics.fmean(t["native"])
        out[str(card)] = row
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--native", nargs="+", required=True)
    ap.add_argument("--candidate", nargs="+", required=True)
    ap.add_argument("--expect-views", type=int, default=108)
    ap.add_argument("--json", help="write the full summary here")
    a = ap.parse_args()

    native = [load(p) for p in a.native]
    cand = [load(p) for p in a.candidate]
    ref_views = native[0]["d"].get("eval_views")
    bad = {r["path"]: why for r in native + cand
           if (why := invalid_reasons(r, ref_views, a.expect_views))}
    summary = {"rule": RULE, "n_views": a.expect_views, "invalid": bad,
               "native": [r["path"] for r in native], "candidate": [r["path"] for r in cand]}
    if bad:
        for p, why in bad.items():
            print(f"INVALID {p}: {'; '.join(why)}")
        summary["result"] = "INVALID"
        return finish(summary, a.json, 2)

    n = a.expect_views
    print(f"views: {n}   native runs: {len(native)}   candidate runs: {len(cand)}\n")
    print("| metric | native mean | native range | margin | candidate mean | worse by | result |")
    print("|---|---:|---:|---:|---:|---:|---|")
    failures, noisy, summary["primary"] = [], [], {}
    for m in METRICS:
        nm = [statistics.fmean(r["d"][m]) for r in native]
        cm = [statistics.fmean(r["d"][m]) for r in cand]
        ref, rng, c = statistics.fmean(nm), max(nm) - min(nm), statistics.fmean(cm)
        margin, w = primary_margin(m, ref), worse_by(m, c, ref)
        ok = w <= margin
        if rng > margin:
            noisy.append(f"{m}: native range {rng:.6g} > margin {margin:.6g}")
        if not ok:
            failures.append(f"primary {m}: worse by {w:.6g} > margin {margin:.6g}")
        summary["primary"][m] = {"native_mean": ref, "native_range": rng, "margin": margin,
                                 "candidate_mean": c, "worse_by": w, "pass": ok}
        print(f"| {m} | {ref:.6f} | {rng:.6f} | {margin:.6f} | {c:.6f} | {w:+.6f} | "
              f"{'pass' if ok else 'FAIL'} |")

    print("\n| metric | regressing views | allowed | worst view worse by | result |")
    print("|---|---:|---:|---:|---|")
    summary["secondary"] = {}
    for m in METRICS:
        count, worst = view_regressions(m, cand, native, n)
        ok = count / n <= RULE["view_fraction_max"]
        if not ok:
            failures.append(f"secondary {m}: {count}/{n} views regress")
        if m == "psnr" and worst > RULE["worst_view_psnr_db"]:
            ok = False
            failures.append(f"secondary psnr: a view is {worst:.3f} dB worse")
        summary["secondary"][m] = {"regressing": count, "worst_worse_by": worst, "pass": ok}
        print(f"| {m} | {count}/{n} | {RULE['view_fraction_max']:.0%} | {worst:+.4f} | "
              f"{'pass' if ok else 'FAIL'} |")

    summary["timing"] = timing(native, cand)
    print("\n| card | native training_time s | candidate training_time s | ratio |")
    print("|---|---|---|---:|")
    for card, t in summary["timing"].items():
        ratio = f"{t['ratio']:.4f}" if "ratio" in t else "-"
        print(f"| {card} | {[round(x, 1) for x in t['native']]} | "
              f"{[round(x, 1) for x in t['candidate']]} | {ratio} |")

    summary["failures"], summary["noise"] = failures, noisy
    if noisy:
        result, code = "INCONCLUSIVE", 3
    else:
        result, code = ("FAIL", 1) if failures else ("PASS", 0)
    summary["result"] = result
    print("\nRESULT:", result)
    for line in noisy + failures:
        print("  -", line)
    return finish(summary, a.json, code)


def finish(summary, path, code):
    if path:
        with open(path, "w", encoding="utf-8") as f:
            json.dump(summary, f, indent=2)
    sys.exit(code)


if __name__ == "__main__":
    main()
