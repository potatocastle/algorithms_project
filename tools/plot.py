"""측정 CSV로 그래프(SVG)와 요약 표를 만든다. 직접 작성 (그리기 도구는 svgchart.py).

    make charts      # 또는  python3 tools/plot.py

입력 : results/results.csv          (make bench)
       results/results_nocount.csv  (make bench-nocount, 없으면 그 표만 건너뜀)
출력 : results/*.svg, results/summary.md

표준 모듈만 쓴다. 이 스크립트는 측정을 다시 하지 않는다 — CSV만 읽는다.
그래서 같은 CSV면 언제나 같은 그림·같은 표가 나온다.
"""

import csv
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import loc  # noqa: E402
import svgchart  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
RES = ROOT / "results"
ALGOS = ["naive", "kmp", "boyerMoore"]
NS = [1000, 10000, 100000, 1000000]
MS = [4, 16, 64, 256]
TEXT_LABEL = {"binary": "2글자 {0,1}", "dna": "DNA {A,C,G,T}", "english": "영어 원문", "worst": "최악 aⁿ"}
NMAX = NS[-1]


def load(path):
    rows = list(csv.DictReader(open(path, encoding="utf-8")))
    for r in rows:
        for k in ("n", "m", "reps", "inner", "pre_compares", "search_compares",
                  "total_compares", "extra_bytes", "matches", "correct"):
            r[k] = int(r[k])
        for k in ("median_ns", "min_ns", "max_ns", "compares_per_n"):
            r[k] = float(r[k])
    return rows


def index(rows):
    return {(r["scope"], r["text"], r["pattern"], r["n"], r["m"], r["algo"]): r for r in rows}


def get(ix, text, pattern, n, m, algo, scope="main"):
    return ix[(scope, text, pattern, n, m, algo)]


def ms_(ns):
    return ns / 1e6


def pat_of(text, which):
    """which 0 = 잘라낸 패턴(최악은 aᵐ⁻¹b), 1 = 무작위 패턴(최악은 baᵐ⁻¹)."""
    if text == "worst":
        return ["a^(m-1)b", "ba^(m-1)"][which]
    return ["extract", "random"][which]


def slope(xs, ys):
    return svgchart.loglog_slope(xs, ys)


# --- 그래프 -------------------------------------------------------------------

def charts(ix, nocount_ix):
    out = []

    # 1) n을 키우며: 입력별, m = 64, 잘라낸 패턴
    for text in ("binary", "dna", "english"):
        p = pat_of(text, 0)
        series = {a: [ms_(get(ix, text, p, n, 64, a)["median_ns"]) for n in NS] for a in ALGOS}
        out.append(svgchart.line_chart(
            RES / f"growth-time-{text}.svg",
            f"n을 키우며 — {TEXT_LABEL[text]} (m = 64, 잘라낸 패턴)",
            "실행 시간(전처리+검색) 중앙값, log–log. 기울기 ≈ 1 이면 선형",
            NS, series, "텍스트 길이 n", "시간(ms)"))

    # 2) 최악 입력: T = aⁿ, P = aᵐ⁻¹b, m = 256 — 시간과 비교 횟수
    for field, label, fname in (("median_ns", "시간(ms)", "growth-worst-time"),
                                ("total_compares", "문자 비교 횟수", "growth-worst-compares")):
        series = {}
        for a in ALGOS:
            vals = [get(ix, "worst", "a^(m-1)b", n, 256, a)[field] for n in NS]
            series[a] = [ms_(v) for v in vals] if field == "median_ns" else vals
        out.append(svgchart.line_chart(
            RES / f"{fname}.svg",
            "최악 입력 T = aⁿ, P = aᵐ⁻¹b (m = 256)",
            "단순 비교는 위치마다 m번 비교한다 — n·m",
            NS, series, "텍스트 길이 n", label))

    # 3) 최악 입력에서 m을 키우며 (n = 10^6): 단순 비교만 m에 비례하는가
    series = {a: [get(ix, "worst", "a^(m-1)b", NMAX, m, a)["total_compares"] for m in MS] for a in ALGOS}
    out.append(svgchart.line_chart(
        RES / "worst-m-compares.svg",
        "최악 입력에서 m을 키우며 (n = 10⁶, P = aᵐ⁻¹b)",
        "기울기 ≈ 1 이면 비교 횟수가 m에 비례",
        MS, series, "패턴 길이 m", "문자 비교 횟수", xtick_fmt="{}"))

    # 4) m을 키우며 (n = 10^6): 입력별 비교 횟수/n 과 시간
    for text in ("binary", "dna", "english"):
        for which in (0, 1):
            p = pat_of(text, which)
            series = {a: [get(ix, text, p, NMAX, m, a)["compares_per_n"] for m in MS] for a in ALGOS}
            # 4.3절 그래프(영어·무작위)는 naive와 kmp의 값이 거의 같아 선이 겹친다.
            # naive를 점선으로 바꾸고 kmp 위에 그려 둘 다 보이게 한다.
            overlap = dict(styles={"naive": ("#0072B2", "1.5 4.5")}, front=("naive",)) \
                if (text, p) == ("english", "random") else {}
            out.append(svgchart.line_chart(
                RES / f"m-compares-{text}-{p}.svg",
                f"m을 키우며 — {TEXT_LABEL[text]}, {'잘라낸' if which == 0 else '무작위'} 패턴 (n = 10⁶)",
                "비교 횟수 / n. 1 미만이면 모든 글자를 보지 않고 건너뛴 것",
                MS, series, "패턴 길이 m", "비교 / n", annotate_slope=False, xtick_fmt="{}", **overlap))
            series = {a: [ms_(get(ix, text, p, NMAX, m, a)["median_ns"]) for m in MS] for a in ALGOS}
            out.append(svgchart.line_chart(
                RES / f"m-time-{text}-{p}.svg",
                f"m을 키우며 — {TEXT_LABEL[text]}, {'잘라낸' if which == 0 else '무작위'} 패턴 (n = 10⁶)",
                "실행 시간 중앙값 (전처리 + 검색)",
                MS, series, "패턴 길이 m", "시간(ms)", annotate_slope=False, xtick_fmt="{}", **overlap))

    # 5) 알파벳 크기 (H2): n = 10^6, m = 64, 잘라낸 패턴
    groups = ["binary", "dna", "english"]
    for field, label, fname, fmt in (
            ("median_ns", "시간(ms)", "alphabet-time", svgchart.ms),
            ("compares_per_n", "비교 / n", "alphabet-compares", lambda v: f"{v:.2f}")):
        series = {}
        for a in ALGOS:
            vals = [get(ix, t, "extract", NMAX, 64, a)[field] for t in groups]
            series[a] = [ms_(v) for v in vals] if field == "median_ns" else vals
        out.append(svgchart.grouped_bar_chart(
            RES / f"{fname}.svg",
            "알파벳 크기에 따라 (n = 10⁶, m = 64, 잘라낸 패턴)",
            "글자 종류 σ = 2 · 4 · 82(영어)",
            ["2글자 σ=2", "DNA σ=4", "영어"], series, label, value_label=fmt))

    # 6) H4: 비교 횟수 순위와 시간 순위 (n = 10^6, m = 4)
    cases = [("english", "random"), ("english", "extract"), ("dna", "extract"), ("binary", "extract")]
    names = ["영어·무작위", "영어·잘라냄", "DNA", "2글자"]
    for field, label, fname, fmt in (
            ("median_ns", "시간(ms)", "h4-time", svgchart.ms),
            ("compares_per_n", "비교 / n", "h4-compares", lambda v: f"{v:.2f}")):
        series = {}
        for a in ALGOS:
            vals = [get(ix, t, p, NMAX, 4, a)[field] for t, p in cases]
            series[a] = [ms_(v) for v in vals] if field == "median_ns" else vals
        out.append(svgchart.grouped_bar_chart(
            RES / f"{fname}.svg",
            "짧은 패턴 m = 4, n = 10⁶ — 비교 횟수와 시간",
            "비교가 적다고 빠르지 않다",
            names, series, label, value_label=fmt))

    # 7) 보조 실험: T = aⁿ, P = aᵐ (모든 위치가 출현) — 보이어-무어의 최악
    series = {a: [ms_(get(ix, "worst", "a^m", NMAX, m, a, "allmatch")["median_ns"]) for m in MS] for a in ALGOS}
    out.append(svgchart.line_chart(
        RES / "allmatch-time.svg",
        "보조 실험: T = aⁿ, P = aᵐ (모든 위치가 출현, n = 10⁶)",
        "착한 접미사 규칙만으로는 한 칸씩만 밀린다 → 보이어-무어도 n·m",
        MS, series, "패턴 길이 m", "시간(ms)", xtick_fmt="{}"))

    # 8) 메모리: 전처리 테이블 바이트
    series = {a: [max(1, get(ix, "english", "extract", NMAX, m, a)["extra_bytes"]) for m in MS] for a in ALGOS}
    out.append(svgchart.line_chart(
        RES / "memory.svg",
        "전처리 테이블이 추가로 쓰는 메모리",
        "단순 비교는 0 B (그림에는 1로 찍음). 보이어-무어는 σ=256 표 2KB가 바닥",
        MS, series, "패턴 길이 m", "바이트", annotate_slope=False, xtick_fmt="{}"))

    # 9) 카운터 비용: 카운터 없이 잰 시간 / 카운터 있이 잰 시간
    if nocount_ix is not None:
        cases = [("binary", "extract"), ("dna", "extract"), ("english", "extract"), ("worst", "a^(m-1)b")]
        series = {a: [nocount_ix[("main", t, p, NMAX, 64, a)]["median_ns"] / get(ix, t, p, NMAX, 64, a)["median_ns"]
                      for t, p in cases] for a in ALGOS}
        out.append(svgchart.grouped_bar_chart(
            RES / "counter-overhead.svg",
            "비교 카운터를 뺐을 때 시간 비율 (n = 10⁶, m = 64)",
            "1.0 = 카운터가 시간에 영향 없음, 1 미만 = 카운터를 빼니 빨라짐",
            ["2글자", "DNA", "영어", "최악"], series, "카운터 없음 / 있음",
            value_label=lambda v: f"{v:.2f}"))
    return out


# --- 요약 표 (results/summary.md) ---------------------------------------------

def fastest(vals):
    return min(vals, key=lambda kv: kv[1])[0]


def summary(rows, ix, nocount_ix):
    lines = []
    w = lines.append
    bad = [r for r in rows if not r["correct"]]
    combos = len({(r["scope"], r["text"], r["pattern"], r["n"], r["m"]) for r in rows if r["scope"] == "main"})
    w("# 측정 요약 (tools/plot.py가 results/results.csv로 자동 생성)\n")
    env = RES / "env.txt"
    if env.exists():
        w("```text\n" + env.read_text(encoding="utf-8").strip() + "\n```\n")
    w(f"- 본 실험 조합: {combos}개 × 방식 {len(ALGOS)}개, 반복 {rows[0]['reps']}회 중앙값")
    w(f"- 정확성: strstr 반복 결과와 다른 행 **{len(bad)}개** (전체 {len(rows)}행)\n")

    # 표 1: n = 10^6 전체
    w("## 1. n = 10⁶ 전체 결과\n")
    w("시간은 ms(중앙값), 비교/n은 (전처리+검색 비교)/n. **굵게** = 그 행에서 가장 빠름.\n")
    w("| 입력 | 패턴 | m | naive ms | kmp ms | BM ms | naive 비교/n | kmp 비교/n | BM 비교/n | 출현 수 |")
    w("|---|---|---:|---:|---:|---:|---:|---:|---:|---:|")
    for text in ("binary", "dna", "english", "worst"):
        for which in (0, 1):
            p = pat_of(text, which)
            for m in MS:
                rs = [get(ix, text, p, NMAX, m, a) for a in ALGOS]
                best = fastest([(r["algo"], r["median_ns"]) for r in rs])
                t = [(f"**{ms_(r['median_ns']):.3f}**" if r["algo"] == best else f"{ms_(r['median_ns']):.3f}") for r in rs]
                c = [f"{r['compares_per_n']:.3f}" for r in rs]
                w(f"| {text} | {p} | {m} | {' | '.join(t)} | {' | '.join(c)} | {rs[0]['matches']} |")
    w("")

    # 표 2: log–log 기울기 (n에 대한 증가 차수)
    w("## 2. n에 대한 log–log 기울기 (n = 10³ … 10⁶, 최소제곱)\n")
    w("기울기 1 = 선형. 시간 기울기는 작은 n에서 고정 비용 때문에 1보다 작게 나올 수 있다.\n")
    w("| 입력 | 패턴 | m | naive 시간 | kmp 시간 | BM 시간 | naive 비교 | kmp 비교 | BM 비교 |")
    w("|---|---|---:|---:|---:|---:|---:|---:|---:|")
    for text in ("binary", "dna", "english", "worst"):
        for which in (0, 1):
            p = pat_of(text, which)
            for m in (16, 256):
                ts = [slope(NS, [get(ix, text, p, n, m, a)["median_ns"] for n in NS]) for a in ALGOS]
                cs = [slope(NS, [max(1, get(ix, text, p, n, m, a)["total_compares"]) for n in NS]) for a in ALGOS]
                w(f"| {text} | {p} | {m} | " + " | ".join(f"{v:.2f}" for v in ts) + " | "
                  + " | ".join(f"{v:.2f}" for v in cs) + " |")
    w("\nm에 대한 기울기 (n = 10⁶, 최악 입력 P = aᵐ⁻¹b, m = 4 … 256):\n")
    w("| 방식 | 비교 횟수 기울기 | 시간 기울기 |")
    w("|---|---:|---:|")
    for a in ALGOS:
        c = slope(MS, [get(ix, "worst", "a^(m-1)b", NMAX, m, a)["total_compares"] for m in MS])
        t = slope(MS, [get(ix, "worst", "a^(m-1)b", NMAX, m, a)["median_ns"] for m in MS])
        w(f"| {a} | {c:.2f} | {t:.2f} |")
    w("")

    # 표 3: 가설
    w("## 3. 가설 확인 (중간 제출 9장)\n")
    # H1
    h1 = []
    for p in ("extract", "random"):
        for m in (64, 256):
            rs = {a: get(ix, "english", p, NMAX, m, a) for a in ALGOS}
            best = fastest([(a, r["median_ns"]) for a, r in rs.items()])
            h1.append((p, m, best, rs["boyerMoore"]["compares_per_n"]))
    ok1 = all(b == "boyerMoore" and c < 1 for _, _, b, c in h1)
    w(f"**H1** 영어 원문·긴 패턴(m = 64, 256)에서 BM이 가장 빠르고 비교/n < 1 → **{'성립' if ok1 else '부분 성립'}**\n")
    for p, m, b, c in h1:
        w(f"- {p}, m={m}: 가장 빠름 = {b}, BM 비교/n = {c:.3f}")
    # H2
    w("")
    w("**H2** 2글자 알파벳에서는 BM의 이점이 사라진다 (n = 10⁶, 잘라낸 패턴, naive 시간 ÷ BM 시간):\n")
    w("| m | 2글자 | DNA | 영어 |")
    w("|---:|---:|---:|---:|")
    for m in MS:
        ratios = [get(ix, t, "extract", NMAX, m, "naive")["median_ns"] / get(ix, t, "extract", NMAX, m, "boyerMoore")["median_ns"]
                  for t in ("binary", "dna", "english")]
        w(f"| {m} | " + " | ".join(f"{v:.2f}×" for v in ratios) + " |")
    # H3
    w("")
    sn = slope(MS, [get(ix, "worst", "a^(m-1)b", NMAX, m, "naive")["total_compares"] for m in MS])
    sk = slope(MS, [get(ix, "worst", "a^(m-1)b", NMAX, m, "kmp")["total_compares"] for m in MS])
    nn = slope(NS, [get(ix, "worst", "a^(m-1)b", n, 256, "naive")["total_compares"] for n in NS])
    kn = slope(NS, [get(ix, "worst", "a^(m-1)b", n, 256, "kmp")["total_compares"] for n in NS])
    w(f"**H3** 최악 입력에서 단순 비교만 n·m에 비례 → m 기울기 naive {sn:.2f} / kmp {sk:.2f}, "
      f"n 기울기 naive {nn:.2f} / kmp {kn:.2f} → **{'성립' if sn > 0.9 and abs(sk) < 0.1 else '불성립'}**\n")
    # H4
    w("**H4** 평범한 입력에서 KMP는 비교 횟수로는 앞서도 시간은 단순 비교보다 느릴 수 있다 "
      "(n = 10⁶, kmp 비교 < naive 비교 인 조합 중 kmp가 더 느린 비율):\n")
    w("| 입력 | kmp 비교 < naive 비교 | 그중 kmp 시간 > naive 시간 |")
    w("|---|---:|---:|")
    for text in ("binary", "dna", "english"):
        fewer = slower = 0
        for p in ("extract", "random"):
            for m in MS:
                k = get(ix, text, p, NMAX, m, "kmp")
                nv = get(ix, text, p, NMAX, m, "naive")
                if k["total_compares"] < nv["total_compares"]:
                    fewer += 1
                    slower += k["median_ns"] > nv["median_ns"]
        w(f"| {text} | {fewer} / 8 | {slower} / {fewer} |")
    w("")
    # 비교 순위 ≠ 시간 순위
    flips = []
    for text in ("binary", "dna", "english", "worst"):
        for which in (0, 1):
            p = pat_of(text, which)
            for m in MS:
                rs = [get(ix, text, p, NMAX, m, a) for a in ALGOS]
                by_c = [r["algo"] for r in sorted(rs, key=lambda r: r["total_compares"])]
                by_t = [r["algo"] for r in sorted(rs, key=lambda r: r["median_ns"])]
                if by_c[0] != by_t[0]:
                    flips.append((text, p, m, by_c[0], by_t[0]))
    w(f"비교 횟수 1위와 시간 1위가 다른 조합 (n = 10⁶): **{len(flips)} / 32**\n")
    if flips:
        w("| 입력 | 패턴 | m | 비교 1위 | 시간 1위 |")
        w("|---|---|---:|---|---|")
        for f in flips:
            w("| " + " | ".join(str(x) for x in f) + " |")
    w("")

    # 표 4: 보조 실험
    w("## 4. 보조 실험: T = aⁿ, P = aᵐ (n = 10⁶, 모든 위치가 출현)\n")
    w("| m | naive ms | kmp ms | BM ms | naive 비교/n | kmp 비교/n | BM 비교/n |")
    w("|---:|---:|---:|---:|---:|---:|---:|")
    for m in MS:
        rs = [get(ix, "worst", "a^m", NMAX, m, a, "allmatch") for a in ALGOS]
        w(f"| {m} | " + " | ".join(f"{ms_(r['median_ns']):.3f}" for r in rs) + " | "
          + " | ".join(f"{r['compares_per_n']:.3f}" for r in rs) + " |")
    w("")

    # 표 5: 메모리
    w("## 5. 메모리 (전처리 테이블 바이트, 64비트에서 size_t·ptrdiff_t = 8B)\n")
    w("| m | naive | kmp | boyerMoore |")
    w("|---:|---:|---:|---:|")
    for m in MS:
        w(f"| {m} | " + " | ".join(str(get(ix, "english", "extract", NMAX, m, a)["extra_bytes"]) for a in ALGOS) + " |")
    w("")

    # 표 6: 카운터 비용
    if nocount_ix is not None:
        w("## 6. 비교 카운터가 시간에 준 영향 (카운터 없음 ÷ 있음, n = 10⁶, 모든 m·패턴의 기하평균)\n")
        w("| 입력 | naive | kmp | boyerMoore |")
        w("|---|---:|---:|---:|")
        for text in ("binary", "dna", "english", "worst"):
            cells = []
            for a in ALGOS:
                prod, cnt = 1.0, 0
                for which in (0, 1):
                    p = pat_of(text, which)
                    for m in MS:
                        prod *= nocount_ix[("main", text, p, NMAX, m, a)]["median_ns"] / get(ix, text, p, NMAX, m, a)["median_ns"]
                        cnt += 1
                cells.append(f"{prod ** (1 / cnt):.2f}")
            w(f"| {text} | " + " | ".join(cells) + " |")
        w("")

    # 표 7: 코드 줄 수
    w("## 7. 구현 난이도: 코드 줄 수 (주석·빈 줄 제외, tools/loc.py)\n")
    w("| 방식 | 줄 수 |")
    w("|---|---:|")
    for a, n in loc.count_all().items():
        w(f"| {a} | {n} |")
    w("")
    (RES / "summary.md").write_text("\n".join(lines), encoding="utf-8")
    return RES / "summary.md"


def main():
    path = RES / "results.csv"
    if not path.exists():
        sys.exit("results/results.csv가 없다. 먼저 make bench")
    rows = load(path)
    ix = index(rows)
    nc_path = RES / "results_nocount.csv"
    nocount_ix = index(load(nc_path)) if nc_path.exists() else None
    made = charts(ix, nocount_ix)
    made.append(summary(rows, ix, nocount_ix))
    for p in made:
        print(f"wrote {Path(p).relative_to(ROOT)}")


if __name__ == "__main__":
    main()
