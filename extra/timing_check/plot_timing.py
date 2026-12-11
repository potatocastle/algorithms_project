"""측정 방식 검증 실험 → 그래프와 요약 표. 직접 작성 (그리기 도구는 tools/svgchart.py).

    make extra-timing   # 측정 후 자동으로 불린다
"""

import csv
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import svgchart  # noqa: E402

RES = HERE / "results"
ALGOS = ["naive", "kmp", "boyerMoore"]
TEXTS = ["binary", "dna", "english"]
LABEL = {"binary": "2글자", "dna": "DNA", "english": "영어"}


def load():
    rows = list(csv.DictReader(open(RES / "timing_check.csv", encoding="utf-8")))
    ix = {}
    for r in rows:
        for k in ("n", "m", "K", "footprint_bytes", "calls", "total_compares"):
            r[k] = int(r[k])
        for k in ("ns_per_call", "ns_per_compare"):
            r[k] = float(r[k])
        ix[(r["text"], r["n"], r["K"], r["algo"])] = r
    return rows, ix


def main():
    rows, ix = load()
    made = []
    ks = sorted({r["K"] for r in rows if r["n"] == 1000})
    for text in TEXTS:
        series = {a: [ix[(text, 1000, k, a)]["ns_per_compare"] for k in ks] for a in ALGOS}
        made.append(svgchart.line_chart(
            HERE / "results" / f"k-{text}.svg",
            f"같은 텍스트 반복 vs 서로 다른 텍스트 K개 — {LABEL[text]} (n = 1,000, m = 16)",
            "K = 1이 본 실험의 방식. K개 텍스트 전부 L2 캐시 안 (최대 1 MB)",
            ks, series, "서로 다른 텍스트 수 K", "비교 한 번당 ns",
            log_axes=True, annotate_slope=False, xtick_fmt="{}",
            vline=48, vline_label="L1 캐시 48 KB"))

    lines = ["# 측정 방식 검증 실험 요약 (plot_timing.py가 자동 생성)\n"]
    env = RES / "env.txt"
    if env.exists():
        lines.append("```text\n" + env.read_text(encoding="utf-8").strip() + "\n```\n")
    lines.append("비교 한 번당 ns (10회 중앙값). K = 서로 다른 텍스트 수, 메모리 = K·n 바이트.\n")
    lines.append("| 입력 | n | K | 메모리 | naive | kmp | boyerMoore |")
    lines.append("|---|---:|---:|---:|---:|---:|---:|")
    for text in TEXTS:
        for r in sorted({(x["n"], x["K"]) for x in rows if x["text"] == text}):
            n, k = r
            fp = ix[(text, n, k, "naive")]["footprint_bytes"]
            cells = " | ".join(f"{ix[(text, n, k, a)]['ns_per_compare']:.2f}" for a in ALGOS)
            lines.append(f"| {LABEL[text]} | {n:,} | {k} | {fp // 1000} KB | {cells} |")
    lines.append("")
    (RES / "summary.md").write_text("\n".join(lines), encoding="utf-8")
    made.append(RES / "summary.md")
    for p in made:
        print(f"wrote {Path(p).relative_to(ROOT)}")


if __name__ == "__main__":
    main()
