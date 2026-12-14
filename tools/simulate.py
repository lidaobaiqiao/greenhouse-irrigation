#!/usr/bin/env python3
"""
浇水策略仿真：在没有硬件的情况下，验证「迟滞阈值」与「浸泡等待」的长期作用。

为什么需要这个模型
------------------
如果直接把"浇水"建模成"整体含水率 +N 个百分点"，那么浸泡等待无法体现任何差异。
真实的过程是分层的：

    浇水 -> 水先进入表层（传感器所在位置，约 0~5cm）
         -> 表层的水按渗透速率慢慢流向根区（5cm 以下）
         -> 根区才是植物真正吸水的地方

这带来一个关键矛盾：**传感器读数不等于根区含水率**。
表层浇完就湿，根区要等渗透才跟上来。

两种控制策略的分歧就在这里：

  策略 A（无浸泡等待）：浇完立刻看传感器 -> 表层虚高 -> 判定"够了" -> 停止。
                        但根区还没喝到水。表层蒸发快，很快又降到阈值以下，
                        再次触发浇水…… 结果是"高频小量"，根区长期偏干。

  策略 B（本项目，带 30 分钟浸泡）：浇完强制沉默 30 分钟，让渗透完成，
                        再看传感器。此时读数代表根区真实状态，
                        若仍不足则再浇一次完整的量。结果是"低频足量"。

这个脚本把上述分歧量化成可对比的数字：浇水次数、启停次数、根区最低含水率、
干旱累计小时数。数据用于支撑设计报告里"为什么要有浸泡等待"这一节。
"""
import argparse
import sys
from dataclasses import dataclass

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")


@dataclass
class Params:
    start_pct: float = 35.0        # 传感器触发阈值
    target_pct: float = 55.0       # 目标阈值
    soak_min: float = 30.0         # 浸泡等待时长
    pump_ml: float = 50.0          # 单次浇水总量
    pot_ml: float = 350.0          # 盆土有效持水量（对应 100%，即一次浇约 14%）
    surface_frac: float = 0.45     # 浇水落在表层的比例，其余直接进入根区
    evap_root: float = 2.2         # 根区每小时蒸发/蒸腾的百分点
    evap_surface_mult: float = 3.0 # 表层蒸发相对根区的倍数
    perc_tau_down: float = 25.0    # 表层->根区下渗时间常数（分钟）
    perc_tau_up: float = 120.0     # 根区->表层毛细上升时间常数（分钟，较慢）
    runoff_frac: float = 0.0       # 径流损失比例：板结/盆底漏水时水没留在土里
    use_soak: bool = True
    use_hysteresis: bool = True


def simulate(p: Params, days: int = 30, dt_min: float = 1.0):
    # 两个独立的"水库"，各自对应一个百分比（相对同一持水量）
    s_surface = 50.0
    s_root = 50.0

    state = "IDLE"
    soak_left = 0.0
    waterings = 0
    cycles = 0
    total_ml = 0.0

    min_root = 100.0
    max_root = 0.0
    dry_min = 0.0
    wet_min = 0.0
    sum_root = 0.0
    n_steps = 0

    steps = int(days * 24 * 60 / dt_min)
    for _ in range(steps):
        # ---- 蒸发 ----
        s_root = max(0.0, s_root - p.evap_root * (s_root / 100.0) * (dt_min / 60.0))
        s_surface = max(0.0, s_surface
                        - p.evap_root * p.evap_surface_mult
                        * (s_surface / 100.0) * (dt_min / 60.0))

        # ---- 渗透：双向流动，向平衡态靠拢 ----
        # 下渗远快于毛细上升（重力作用 > 基质吸力），两者速率不对称。
        # 如果只写单向下渗，表层蒸发快而得不到补给，会永远干燥，
        # 导致控制逻辑无限高频触发——那是模型缺陷，不是控制缺陷。
        diff = s_surface - s_root
        if diff > 0:
            flow = diff * min(1.0, dt_min / p.perc_tau_down)
            s_surface -= flow
            s_root = min(100.0, s_root + flow)
        elif diff < 0:
            flow = -diff * min(1.0, dt_min / p.perc_tau_up)
            flow = min(flow, s_root)          # 不能抽走超过根区现有水量
            s_root -= flow
            s_surface = min(100.0, s_surface + flow)

        # ---- 控制状态机（判据一律用传感器 = 表层读数） ----
        if state == "SOAKING":
            soak_left -= dt_min
            if soak_left <= 0:
                state = "IDLE"
        elif state == "IDLE":
            if s_surface < p.start_pct:
                # 浇水：先扣掉径流损失（水从盆底漏走，没被土壤吸收），
                # 剩下的才是真正进入土壤的部分。
                # 板结土壤 runoff_frac 可达 0.4~0.6，这是"浇了等于没浇"的物理原因。
                total = p.pump_ml / p.pot_ml * 100.0 * (1.0 - p.runoff_frac)
                s_surface = min(100.0, s_surface + total * p.surface_frac)
                s_root = min(100.0, s_root + total * (1.0 - p.surface_frac))
                waterings += 1
                cycles += 1
                total_ml += p.pump_ml

                if p.use_soak:
                    state = "SOAKING"
                    soak_left = p.soak_min
                # 无浸泡：下一分钟立刻用表层读数再次判断

        min_root = min(min_root, s_root)
        max_root = max(max_root, s_root)
        sum_root += s_root
        n_steps += 1
        if s_root < 20:
            dry_min += dt_min
        if s_root > 80:
            wet_min += dt_min

    return {
        "waterings": waterings,
        "total_ml": total_ml,
        "cycles": cycles,
        "min": min_root,
        "max": max_root,
        "mean": sum_root / n_steps if n_steps else 0.0,
        "dry_hours": dry_min / 60,
        "wet_hours": wet_min / 60,
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--days", type=int, default=30)
    args = ap.parse_args()

    print(f"模拟 {args.days} 天，每 {1} 分钟推进一步")
    print("模型：表层/根区双层水库，表层蒸发更快，水按时间常数 25min 渗向根区\n")

    scenarios = [
        ("A 无浸泡等待（浇完立刻复判）", Params(use_soak=False)),
        ("B 本项目（浸泡 30min）",      Params(use_soak=True)),
        ("C 浸泡 60min（过度等待）",    Params(use_soak=True, soak_min=60)),
    ]

    hdr = (f"{'方案':<30}{'浇水次':>8}{'用水ml':>9}{'泵启停':>8}"
           f"{'根区最低':>9}{'根区均值':>9}{'根区最高':>9}{'干旱h':>8}{'积水h':>8}")
    print(hdr)
    print("-" * 98)
    for name, p in scenarios:
        r = simulate(p, args.days)
        print(f"{name:<30}{r['waterings']:>8}{r['total_ml']:>9.0f}{r['cycles']:>8}"
              f"{r['min']:>9.1f}{r['mean']:>9.1f}{r['max']:>9.1f}"
              f"{r['dry_hours']:>8.1f}{r['wet_hours']:>8.1f}")

    print("\n解读：")
    print("  · 浇水次数/用水量：策略的用水效率")
    print("  · 泵启停次数：直接影响水泵寿命，越低越好")
    print("  · 干旱 h：根区含水率低于 20% 的累计小时数，越低越好")


if __name__ == "__main__":
    main()
