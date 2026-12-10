"""두 번 잰 CSV를 견줘 "숫자를 다시 얻을 수 있는가"를 확인한다. 직접 작성.

    make reproduce     # 측정을 한 번 더 돌려 results/results_run2.csv와 견준다
    python3 tools/compare_runs.py results/results.csv results/results_run2.csv

- 환경과 무관한 값(비교 횟수, 메모리, 출현 수, 정확성)은 **한 글자도 달라선 안 된다.**
- 시간은 기계 상태에 따라 흔들린다. 두 측정의 비율(run2/run1) 분포를 보인다.
"""

import csv
import statistics
import sys

EXACT = ["pre_compares", "search_compares", "total_compares", "extra_bytes", "matches", "correct"]
KEY = ["scope", "text", "pattern", "n", "m", "algo"]


def load(path):
    with open(path, encoding="utf-8") as f:
        return {tuple(r[k] for k in KEY): r for r in csv.DictReader(f)}


def main(a_path, b_path):
    a, b = load(a_path), load(b_path)
    if a.keys() != b.keys():
        sys.exit("두 CSV의 조합 목록이 다르다")
    diffs = [k for k in a if any(a[k][c] != b[k][c] for c in EXACT)]
    print(f"조합 {len(a)}행 비교")
    print(f"- 비교 횟수·메모리·출현 수·정확성이 다른 행: {len(diffs)}개")
    for k in diffs[:10]:
        print("   ", k)

    ratios = []
    big = []
    for k in a:
        if int(k[3]) < 100000:   # 작은 n은 따로 보지 않는다 (아래에 전체도 냄)
            continue
        r = float(b[k]["median_ns"]) / float(a[k]["median_ns"])
        ratios.append(r)
        big.append(r)
    allr = [float(b[k]["median_ns"]) / float(a[k]["median_ns"]) for k in a]
    for name, rs in (("n >= 10^5", big), ("전체", allr)):
        rs = sorted(rs)
        q = lambda p: rs[min(len(rs) - 1, int(p * len(rs)))]
        within10 = sum(1 for r in rs if 0.9 <= r <= 1.1) / len(rs)
        print(f"- 시간 비율 run2/run1 ({name}, {len(rs)}행): 중앙값 {statistics.median(rs):.3f}, "
              f"5% {q(0.05):.3f}, 95% {q(0.95):.3f}, ±10% 안: {within10 * 100:.0f}%")
    # 결론이 흔들리는가: 조합마다 "가장 빠른 방식"이 두 측정에서 같은가
    combos = {}
    for k in a:
        combos.setdefault(k[:5], []).append(k)
    same = 0
    same_big = total_big = 0
    for ck, ks in combos.items():
        fa = min(ks, key=lambda k: float(a[k]["median_ns"]))[5]
        fb = min(ks, key=lambda k: float(b[k]["median_ns"]))[5]
        same += fa == fb
        if int(ck[3]) >= 100000:
            total_big += 1
            same_big += fa == fb
    print(f"- 가장 빠른 방식이 두 측정에서 같은 조합: 전체 {same}/{len(combos)}, "
          f"n >= 10^5 에서 {same_big}/{total_big}")
    return 1 if diffs else 0


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1], sys.argv[2]))
