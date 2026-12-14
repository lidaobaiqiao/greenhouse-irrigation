#!/usr/bin/env python3
"""
土壤湿度传感器标定与参数推荐工具

用法：
    python calibrate.py --log serial_log.txt

它从串口日志中提取 [CAL] 开头的标定采样行，或直接读 CSV，
计算标定参数、生成标定曲线图、并给出阈值推荐。
"""
import argparse
import csv
import sys
from pathlib import Path


def parse_pairs(path: Path):
    """支持两种输入：
       1) 串口日志中的 "CAL,raw,pct" 行
       2) CSV 文件，两列 raw,pct
    """
    pairs = []
    with path.open("r", encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            if line.startswith("CAL,"):
                parts = line.split(",")
                if len(parts) >= 3:
                    try:
                        pairs.append((int(parts[1]), float(parts[2])))
                    except ValueError:
                        continue
            elif line[0].isdigit():
                parts = line.split(",")
                if len(parts) >= 2:
                    try:
                        pairs.append((int(parts[0]), float(parts[1])))
                    except ValueError:
                        continue
    return pairs


def linear_fit(pairs):
    """最小二乘拟合 raw -> pct"""
    n = len(pairs)
    if n < 2:
        return None
    sx = sum(p[0] for p in pairs)
    sy = sum(p[1] for p in pairs)
    sxx = sum(p[0] * p[0] for p in pairs)
    sxy = sum(p[0] * p[1] for p in pairs)
    denom = n * sxx - sx * sx
    if denom == 0:
        return None
    k = (n * sxy - sx * sy) / denom
    b = (sy - k * sx) / n
    # R²
    mean_y = sy / n
    ss_tot = sum((p[1] - mean_y) ** 2 for p in pairs)
    ss_res = sum((p[1] - (k * p[0] + b)) ** 2 for p in pairs)
    r2 = 1 - ss_res / ss_tot if ss_tot > 0 else 0.0
    return k, b, r2


def main():
    ap = argparse.ArgumentParser(description="土壤湿度传感器标定工具")
    ap.add_argument("--log", required=True, help="日志或 CSV 文件路径")
    ap.add_argument("--out", default="docs/calibration.png", help="输出图片路径")
    args = ap.parse_args()

    path = Path(args.log)
    if not path.exists():
        print(f"文件不存在：{path}", file=sys.stderr)
        return 1

    pairs = parse_pairs(path)
    if len(pairs) < 2:
        print(f"有效样本不足（{len(pairs)} 个），至少需要 2 个", file=sys.stderr)
        return 1

    print(f"读取到 {len(pairs)} 个标定样本")
    print(f"{'raw':>6} {'pct':>6}")
    for raw, pct in pairs:
        print(f"{raw:>6} {pct:>6.1f}")

    raw_min = min(p[0] for p in pairs)
    raw_max = max(p[0] for p in pairs)
    print(f"\nADC 范围: {raw_min} ~ {raw_max}")

    fit = linear_fit(pairs)
    if fit:
        k, b, r2 = fit
        print(f"线性拟合: pct = {k:.4f} * raw + {b:.2f}   (R² = {r2:.4f})")
        if r2 < 0.95:
            print("⚠ R² < 0.95，说明非线性明显，建议在固件里使用多点标定表而非两点直线")

    # 推荐阈值：以含水率 35% / 55% 为目标，反推 ADC 值
    if fit:
        k, b, _ = fit
        for pct in (35, 55):
            if k != 0:
                raw = (pct - b) / k
                print(f"  含水率 {pct}% ≈ ADC {raw:.0f}")

    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        from matplotlib import font_manager

        # 尝试启用中文字体，找不到就退回英文标签，避免出现方块
        for name in ("Microsoft YaHei", "SimHei", "Noto Sans CJK SC"):
            if any(name in f.name for f in font_manager.fontManager.ttflist):
                plt.rcParams["font.sans-serif"] = [name]
                break
        plt.rcParams["axes.unicode_minus"] = False

        fig, ax = plt.subplots(figsize=(7, 4.5), dpi=150)
        xs = [p[0] for p in pairs]
        ys = [p[1] for p in pairs]
        ax.scatter(xs, ys, s=45, c="#22c55e", zorder=3, label="measured")
        if fit:
            k, b, r2 = fit
            x0, x1 = min(xs), max(xs)
            ax.plot([x0, x1], [k * x0 + b, k * x1 + b],
                    c="#f59e0b", lw=1.6, label=f"fit  R²={r2:.3f}")
        ax.axhline(35, ls="--", c="#94a3b8", lw=1)
        ax.axhline(55, ls="--", c="#38bdf8", lw=1)
        ax.set_xlabel("ADC raw value")
        ax.set_ylabel("Volumetric water content (%)")
        ax.set_title("Soil moisture sensor calibration")
        ax.grid(alpha=.25)
        ax.legend()
        fig.tight_layout()

        out = Path(args.out)
        out.parent.mkdir(parents=True, exist_ok=True)
        fig.savefig(out)
        print(f"\n标定曲线已保存：{out}")
    except ImportError:
        print("\n未安装 matplotlib，跳过绘图（pip install matplotlib）")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
