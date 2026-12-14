#!/usr/bin/env python3
"""参数扫描：找出「浸泡等待」真正产生影响的边界条件。

第一版仿真发现：在"水全部留在土里"的假设下，开不开浸泡等待结果完全一样。
原因是浇水后表层读数必然升高，本身就会抑制连续触发。

真实世界里出现"连续浇水"的条件是：**水没留在土里**。
盆土板结时，水顺着盆壁缝隙和裂缝直接流到盆底漏出，
土壤吸到的水很少，传感器读数几乎不动 —— 系统于是判定"还没浇够，再浇"。
没有浸泡等待时，这个循环可以每分钟重复一次，把一整桶水全部漏在桌面上。

本脚本扫描「径流损失比例」，找出浸泡等待真正起作用的区间。
"""
import sys
from dataclasses import replace
from simulate import Params, simulate

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

base = Params()

print("扫描维度：径流损失比例（模拟盆土板结程度）")
print("固定：单次浇水 50ml / 盆 350ml，浸泡 30 分钟\n")
print(f"{'径流%':>7} | {'无浸泡:浇水次':>14}{'根区均值':>10}{'用水ml':>10}"
      f" | {'有浸泡:浇水次':>14}{'根区均值':>10}{'用水ml':>10} | {'节水':>9}")
print("-" * 100)

for rf in [0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6]:
    pa = replace(base, runoff_frac=rf, use_soak=False)
    pb = replace(base, runoff_frac=rf, use_soak=True)
    ra = simulate(pa, days=30)
    rb = simulate(pb, days=30)
    save = (1 - rb["total_ml"] / ra["total_ml"]) * 100 if ra["total_ml"] else 0
    print(f"{rf*100:>6.0f}% | {ra['waterings']:>14}{ra['mean']:>10.1f}{ra['total_ml']:>10.0f}"
          f" | {rb['waterings']:>14}{rb['mean']:>10.1f}{rb['total_ml']:>10.0f}"
          f" | {save:>8.1f}%")

print("\n「节水」= 有浸泡方案相对无浸泡方案节省的用水量。")
print("径流越大，说明土壤越板结，单次浇水实际吸收越少，")
print("此时若无浸泡等待，系统会因读数不动而反复浇，造成大量浪费。")
