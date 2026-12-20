"""Run with: python tools/tests/test_bench_cli.py build_vulkan/spirula[.exe]"""

import argparse
import json
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from test_train_resume_preset import tiny_dataset


def snapshot(root):
    return {p.relative_to(root): None if p.is_dir() else p.read_bytes() for p in root.rglob("*")}


def check(exe, root, all_devices):
    data = root / "source data"
    tiny_dataset(data)
    mirror = root / "mounted elsewhere"
    shutil.copytree(data, mirror)
    expected = snapshot(data)
    cfg = root / "config.json"
    saved = {"data": str(data), "cap_max": 1024, "quality": "low", "sh_degree": 0,
             "num_iterations": 4, "max_resolution": 32, "refine_every": 1,
             "refine_start_iter": -1, "refine_stop_iter": 4, "output_dir_prefix": str(data / "bad-output")}
    cfg.write_text(json.dumps({"preset": "3dgs", **saved}), encoding="utf-8")
    env = dict(os.environ, APPDATA=str(root), LOCALAPPDATA=str(root), TMP=str(root), TEMP=str(root),
               XDG_CONFIG_HOME=str(root), XDG_CACHE_HOME=str(root), SS_TRAIN_PERF=str(data / "bad-perf"))

    def run(dataset, *args, success=True):
        command = [str(exe), "bench", str(dataset), "--lang", "en", "--cpu-threads", "2",
                   "--config", str(cfg), "--low-splats", "256", "--warmup", "1", "--steps", "2",
                   "--views", "2", *args]
        proc = subprocess.run(command, cwd=root, env=env, timeout=60,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              encoding="utf-8", errors="replace")
        if (proc.returncode == 0) != success:
            raise RuntimeError(f"Unexpected status {proc.returncode}:\n{proc.stdout}")
        return proc.stdout

    def result(path, high):
        obj = json.loads(path.read_text(encoding="utf-8"))
        assert isinstance(obj["device_name"], str) and obj["device_name"], obj
        assert re.fullmatch(r"uuid:[0-9a-f]{32}", obj["device_uuid"]), obj
        assert isinstance(obj["driver"], str) and obj["driver"], obj
        assert re.fullmatch(r"[0-9a-f]{64}", obj["settings_hash"]), obj
        assert obj["low_splats"] == 256 and obj["high_splats"] == high, obj
        assert obj["warmup_steps"] == 1 and obj["timed_steps"] == 2, obj
        assert all(math.isfinite(obj[key]) and obj[key] >= 0 for key in ("a", "b")), obj
        assert max(obj["a"], obj["b"]) > 0, obj
        assert min(obj["low_seconds_per_step"], obj["high_seconds_per_step"]) > 0, obj
        logs = list(path.with_name(path.name + ".bench").glob("perf/*/*/train_perf.csv"))
        assert {log.parent.name for log in logs} == {"256", str(high)}, logs
        return obj

    refused = run(data, "--device", "auto", "-o", str(data / "forbidden.json"), success=False)
    assert "outside the dataset" in refused, refused
    first = root / "one.json"
    run(data, "--device", "auto", "-o", str(first), "--cap-max=512")
    a = result(first, 512)
    second = root / "two.json"
    cfg.write_text(json.dumps({"base_preset": "3dgs", "config": {**saved, "cap_max": 512}}), encoding="utf-8")
    run(mirror, "--device", a["device_uuid"], "-o", str(second))
    b = result(second, 512)
    assert a["settings_hash"] == b["settings_hash"], (a, b)
    if all_devices:
        output = root / "devices"
        run(data, "--devices", "all", "-o", str(output), "--cap-max", "512")
        reports = {p.stem: result(p, 512) for p in output.glob("*.json")}
        assert a["device_uuid"][5:] in reports, reports
        assert all(obj["device_uuid"] == f"uuid:{stem}" and
                   obj["settings_hash"] == a["settings_hash"] for stem, obj in reports.items()), reports
    assert snapshot(data) == expected and snapshot(mirror) == expected
    print("bench CLI: exact counts, valid timings, portable settings hash, no dataset writes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("spirula", type=Path)
    parser.add_argument("--all", action="store_true", help="also benchmark all visible Vulkan devices")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="spirula-bench-") as scratch:
        check(args.spirula.resolve(strict=True), Path(scratch), args.all)
