#!/usr/bin/env python3
"""Analyze F17 timing windows in a Zuma log, without assuming exact FPS."""
import argparse
import re
from pathlib import Path

PERF = re.compile(
    r"^Perf: (\d+) frames; (\d+) late; max (\d+) us; "
    r"avg sim/input (\d+) draw (\d+) present (\d+) work (\d+) us; "
    r"rotation hit/miss (\d+)/(\d+)\s*$"
)

def analyze(lines):
    sessions = []
    session = None
    for line in lines:
        line = line.strip()
        if re.match(r"^zuma \S+: started", line):
            session = {"header": line, "windows": [], "warnings": []}
            sessions.append(session)
        match = PERF.fullmatch(line)
        if not match:
            if session is not None and any(s in line.lower() for s in
                    ("failed", "unavailable", "insufficient", "unable to save", "not enough memory", "invalid ")):
                session["warnings"].append(line)
            continue
        if session is None:
            session = {"header": "Log excerpt (no startup header)", "windows": [], "warnings": []}
            sessions.append(session)
        row = tuple(map(int, match.groups()))
        if not row[0] or row[1] > row[0]:
            session["warnings"].append("Invalid timing window: " + line)
            continue
        session["windows"].append(row)
    return sessions

def summarize(session):
    rows = session["windows"]
    if not rows:
        return None
    frames = sum(r[0] for r in rows)
    late = sum(r[1] for r in rows)
    hits = sum(r[7] for r in rows)
    misses = sum(r[8] for r in rows)
    return {
        "windows": len(rows), "frames": frames, "late": late,
        "late_pct": 100 * late / frames, "max_us": max(r[2] for r in rows),
        **{name: sum(r[0] * r[i] for r in rows) / frames
           for i, name in enumerate(("sim_us", "draw_us", "present_us", "work_us"), 3)},
        "cache_pct": 100 * hits / (hits + misses) if hits + misses else None,
    }

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    sessions = analyze(args.log.read_text(encoding="utf-8", errors="replace").splitlines())
    if not sessions:
        print("No startup or F17 timing records found.")
        return 1
    for session in sessions:
        print(session["header"])
        s = summarize(session)
        if s is None:
            print("  No complete five-second timing windows.")
        else:
            print(f"  {s['windows']} windows, {s['frames']} frames, "
                  f"{s['late']} late ({s['late_pct']:.2f}%)")
            print(f"  Average work {s['work_us']/1000:.2f} ms; max {s['max_us']/1000:.2f} ms")
            print(f"  Simulation/input {s['sim_us']/1000:.2f} ms; draw {s['draw_us']/1000:.2f} ms; "
                  f"present {s['present_us']/1000:.2f} ms")
            if s["cache_pct"] is not None:
                print(f"  Rotation cache hit rate {s['cache_pct']:.2f}%")
        for warning in session["warnings"]:
            print("  Review: " + warning)
    print("Timing windows report wall-clock work; they do not measure exact FPS, CPU utilization or battery power.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
