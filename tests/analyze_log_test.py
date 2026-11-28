import importlib.util
from pathlib import Path

spec = importlib.util.spec_from_file_location("analyze_log", Path(__file__).resolve().parents[1] / "tools/analyze_log.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

rows = [
    "zuma 1.2.0-beta.5: started in .zuma, sound - -",
    "Perf: 200 frames; 2 late; max 30000 us; avg sim/input 1000 draw 6000 present 3000 work 10000 us; rotation hit/miss 80/20",
    "Perf: 100 frames; 8 late; max 40000 us; avg sim/input 2000 draw 9000 present 4000 work 15000 us; rotation hit/miss 20/80",
    "Perf: 0 frames; 1 late; max 0 us; avg sim/input 0 draw 0 present 0 work 0 us; rotation hit/miss 0/0",
    "Unable to save in-stage state; stage checkpoint retained",
    "zuma 1.2.0-beta.5: started in .zuma, sound - -",
]
sessions = module.analyze(rows)
assert len(sessions) == 2
s = module.summarize(sessions[0])
assert s["frames"] == 300 and s["late"] == 10 and s["windows"] == 2
assert s["max_us"] == 40000 and s["draw_us"] == 7000
assert s["cache_pct"] == 50 and len(sessions[0]["warnings"]) == 2
assert module.summarize(sessions[1]) is None
assert module.analyze([]) == []
assert module.summarize(module.analyze(rows[1:2])[0])["frames"] == 200
print("Log analyzer tests passed")
