"""보조 실험 결과 → 그래프(SVG)와 요약 표. 직접 작성 (그리기 도구는 tools/svgchart.py).

    make extra     # 측정 후 자동으로 불린다
    python3 extra/bm_rules/plot_rules.py

입력 : extra/bm_rules/results/bm_rules.csv
       results/results.csv (본 실험, 있으면 단순 비교 시간을 기준선으로 함께 싣는다)
출력 : extra/bm_rules/results/*.svg, extra/bm_rules/results/summary.md
"""

import csv
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import svgchart  # noqa: E402

RES = HERE / "results"
VARIANTS = ["bmFull", "badCharOnly", "goodSuffixOnly", "horspool"]
LABEL = {"bmFull": "BM 전체", "badCharOnly": "나쁜 문자만", "goodSuffixOnly": "착한 접미사만",
         "horspool": "Horspool"}
TEXTS = ["binary", "dna", "english"]
TEXT_LABEL = {"binary": "2글자", "dna": "DNA", "english": "영어", "worst": "최악 aⁿ"}
MS = [4, 16, 64, 256]
N = 1000000

# 계열 색·선 모양 (svgchart의 Okabe-Ito 팔레트에서 고름)
svgchart.SERIES_STYLE.update({
    LABEL["bmFull"]: ("#009E73", "2 3"),
    LABEL["badCharOnly"]: ("#D55E00", "none"),
    LABEL["goodSuffixOnly"]: ("#56B4E9", "7 4"),
    LABEL["horspool"]: ("#8c4799", "4 2 1 2"),
    "나쁜 문자 승": ("#D55E00", "none"),
    "착한 접미사 승": ("#56B4E9", "none"),
    "동점": ("#999999", "none"),
    "단순 비교(본 실험)": ("#0072B2", "none"),
})


def load():
    rows = list(csv.DictReader(open(RES / "bm_rules.csv", encoding="utf-8")))
    ix = {}
    for r in rows:
        for k in ("n", "m", "total_compares", "shifts", "bc_wins", "gs_wins", "ties",
                  "match_shifts", "extra_bytes", "matches", "correct"):
            r[k] = int(r[k])
        for k in ("median_ns", "compares_per_n", "avg_shift"):
            r[k] = float(r[k])
        ix[(r["text"], r["pattern"], r["n"], r["m"], r["variant"])] = r
    return rows, ix


def load_naive():
    path = ROOT / "results" / "results.csv"
    if not path.exists():
        return None
    out = {}
    for r in csv.DictReader(open(path, encoding="utf-8")):
        if r["scope"] == "main" and r["algo"] == "naive":
            out[(r["text"], r["pattern"], int(r["n"]), int(r["m"]))] = float(r["median_ns"])
    return out


def shares(r):
    """어긋남에서 이동을 정한 규칙의 비율 (출현 뒤 이동은 뺀다)."""
    total = r["bc_wins"] + r["gs_wins"] + r["ties"]
    if total == 0:
        return 0.0, 0.0, 0.0
    return r["bc_wins"] / total * 100, r["gs_wins"] / total * 100, r["ties"] / total * 100


def charts(ix, naive):
    made = []
    for text in TEXTS:
        series = {LABEL[v]: [ix[(text, "extract", N, m, v)]["avg_shift"] for m in MS] for v in VARIANTS}
        made.append(svgchart.line_chart(
            RES / f"shift-{text}.svg",
            f"평균 이동 칸 수 — {TEXT_LABEL[text]} (n = 10⁶, 잘라낸 패턴)",
            "한 번 어긋날 때 패턴을 평균 몇 칸 밀었나. 클수록 텍스트를 덜 본다",
            MS, series, "패턴 길이 m", "평균 이동(칸)", annotate_slope=False, xtick_fmt="{}"))
        sh = [shares(ix[(text, "extract", N, m, "bmFull")]) for m in MS]
        made.append(svgchart.grouped_bar_chart(
            RES / f"rule-share-{text}.svg",
            f"BM 전체에서 이동을 정한 규칙 — {TEXT_LABEL[text]} (n = 10⁶, 잘라낸 패턴)",
            "어긋날 때마다 두 규칙 중 더 멀리 간 쪽을 셌다 (%)",
            [f"m = {m}" for m in MS],
            {"나쁜 문자 승": [s[0] for s in sh], "착한 접미사 승": [s[1] for s in sh], "동점": [s[2] for s in sh]},
            "비율(%)", value_label=lambda v: f"{v:.0f}"))

    groups = TEXTS
    series = {LABEL[v]: [ix[(t, "extract", N, 256, v)]["median_ns"] / 1e6 for t in groups] for v in VARIANTS}
    if naive is not None:
        series["단순 비교(본 실험)"] = [naive[(t, "extract", N, 256)] / 1e6 for t in groups]
    made.append(svgchart.grouped_bar_chart(
        RES / "time-m256.svg",
        "실행 시간 (n = 10⁶, m = 256, 잘라낸 패턴)",
        "2글자에서 나쁜 문자 규칙만 쓰면 단순 비교보다도 느려진다",
        [TEXT_LABEL[t] for t in groups], series, "시간(ms)", value_label=svgchart.ms))
    return made


def summary(rows, ix, naive):
    lines = []
    w = lines.append
    bad = [r for r in rows if not r["correct"]]
    w("# 보조 실험 요약: 보이어-무어의 두 규칙 (plot_rules.py가 자동 생성)\n")
    env = RES / "env.txt"
    if env.exists():
        w("```text\n" + env.read_text(encoding="utf-8").strip() + "\n```\n")
    w(f"- 조합: {len(rows) // len(VARIANTS)}개 × 변형 {len(VARIANTS)}개, 반복 {rows[0]['reps']}회 중앙값")
    w(f"- 정확성: strstr 반복 결과와 다른 행 **{len(bad)}개**\n")

    for pattern, plabel in (("extract", "잘라낸 패턴"), ("random", "무작위 패턴")):
        w(f"## n = 10⁶, {plabel}\n")
        w("평균 이동(칸) / 비교/n / 시간(ms). **굵게** = 그 행에서 가장 빠른 변형.")
        if naive is not None:
            w("마지막 칸은 본 실험의 단순 비교 시간(같은 PC, 같은 입력).\n")
        head = "| 입력 | m | " + " | ".join(LABEL[v] for v in VARIANTS) + (" | 단순 비교 ms |" if naive else " |")
        w(head)
        w("|---|---:|" + "---|" * len(VARIANTS) + ("---:|" if naive else ""))
        for text in TEXTS:
            for m in MS:
                rs = [ix[(text, pattern, N, m, v)] for v in VARIANTS]
                best = min(rs, key=lambda r: r["median_ns"])["variant"]
                cells = []
                for r in rs:
                    t = f"{r['median_ns'] / 1e6:.2f}"
                    if r["variant"] == best:
                        t = f"**{t}**"
                    cells.append(f"{r['avg_shift']:.1f} / {r['compares_per_n']:.2f} / {t}")
                tail = f" | {naive[(text, pattern, N, m)] / 1e6:.2f} |" if naive else " |"
                w(f"| {TEXT_LABEL[text]} | {m} | " + " | ".join(cells) + tail)
        w("")

    w("## BM 전체에서 이동을 정한 규칙 (n = 10⁶, 잘라낸 패턴, %)\n")
    w("| 입력 | m | 나쁜 문자 승 | 착한 접미사 승 | 동점 |")
    w("|---|---:|---:|---:|---:|")
    for text in TEXTS + ["worst"]:
        p = "a^(m-1)b" if text == "worst" else "extract"
        for m in MS:
            b, g, t = shares(ix[(text, p, N, m, "bmFull")])
            w(f"| {TEXT_LABEL[text]} | {m} | {b:.0f} | {g:.0f} | {t:.0f} |")
    w("")

    w("## 메모리 (전처리 표 바이트)\n")
    w("| m | " + " | ".join(LABEL[v] for v in VARIANTS) + " |")
    w("|---:|" + "---:|" * len(VARIANTS))
    for m in MS:
        w(f"| {m} | " + " | ".join(str(ix[("english", "extract", N, m, v)]["extra_bytes"]) for v in VARIANTS) + " |")
    w("")
    (RES / "summary.md").write_text("\n".join(lines), encoding="utf-8")
    return RES / "summary.md"


def main():
    rows, ix = load()
    naive = load_naive()
    made = charts(ix, naive)
    made.append(summary(rows, ix, naive))
    for p in made:
        print(f"wrote {Path(p).relative_to(ROOT)}")


if __name__ == "__main__":
    main()
