# 보조 실험: 보이어-무어의 두 규칙은 각각 얼마나 일하는가

본 실험(단순 비교 · KMP · 보이어-무어 비교)과 **분리된** 보조 실험이다. 본 실험의 코드(`src/`의
세 방식)와 결과(`results/`)는 바꾸지 않는다. 보고서에는 6장(장단점)에서만 다룬다.

- 요약 표 (자동 생성): [results/summary.md](results/summary.md)
- 원본 측정값: [results/bm_rules.csv](results/bm_rules.csv) · 측정 환경: [results/env.txt](results/env.txt)

## 왜 했나

본 실험의 보이어-무어는 어긋날 때마다 **나쁜 문자 규칙**과 **착한 접미사 규칙** 중 더 멀리 가는 쪽으로
민다. 본 실험은 그 결과만 쟀기 때문에 어느 규칙이 얼마나 기여했는지는 알 수 없었다. 특히 "2글자
알파벳에서도 BM이 빨랐던 것은 착한 접미사 규칙 덕분"이라는 해석은 측정이 아니라 추론이었다.
이 실험은 그 추론을 직접 확인한다.

## 무엇을 비교했나

| 변형 | 이동 규칙 | 출처 |
|---|---|---|
| `bmFull` | 두 규칙 중 더 먼 쪽 (= 본 실험의 보이어-무어) + **어느 규칙이 이겼는지 집계** | Charras & Lecroq BM 코드, 집계를 더함 |
| `badCharOnly` | 나쁜 문자 규칙만. 어긋난 텍스트 글자를 패턴 안의 마지막 같은 글자에 맞춤 (0 이하면 1칸) | 직접 작성 (BM에서 착한 접미사 규칙을 뺌) |
| `goodSuffixOnly` | 착한 접미사 규칙만. 이미 맞은 꼬리가 패턴에 다시 나오는 자리로 맞춤 | 직접 작성 (BM에서 나쁜 문자 규칙을 뺌) |
| `horspool` | 패턴 끝에 놓인 텍스트 글자 하나로만 이동을 정하는, 나쁜 문자 규칙의 단순화판 | Charras & Lecroq Horspool 코드 |

`bmFull`·`badCharOnly`·`goodSuffixOnly`는 **비교 루프(오른쪽→왼쪽)가 완전히 같고 이동 규칙만 다르다.**
그래서 차이가 곧 규칙의 차이다. Horspool은 널리 쓰이는 "나쁜 문자 규칙만 쓴 판"이라 참고로 넣었다
(중간 제출 6장에서 "필요하면 Horspool 변형을 보조로 함께 잰다"고 한 부분).

## 측정 조건 — 본 실험과 같음

- 입력: `src/inputs.c`의 같은 함수·같은 씨앗 → 128조합(4 입력 × 4 n × 4 m × 2 패턴)이 본 실험과 바이트 단위로 같다
- 시간: `CLOCK_MONOTONIC`, 10회 중앙값, 작은 n은 `max(1, 10⁶/n)`번 묶어 잼, 반복마다 변형 순서 회전
- 비교 횟수: `src/search.h`의 `COUNT_CMP` (본 실험과 같은 카운터)
- 정확성: 매 조합 `strstr` 반복 결과와 대조 → **512행 모두 일치**
- 더 잰 것: 이동 횟수, 평균 이동 칸 수, `bmFull`에서 이동을 정한 규칙(나쁜 문자 승 / 착한 접미사 승 / 동점)
- 환경: 본 실험과 같은 PC (Intel Core i5-1240P, gcc 11.4, `-std=c11 -O2`)

`make extra-test`는 네 변형의 정확성(무작위 900회 + 예시)과 함께, **`bmFull`이 본 실험의
`boyerMooreSearch`와 비교 횟수·출현·메모리까지 똑같은지**(200회)를 확인한다. 집계만 더했지 동작은
바꾸지 않았다는 증거다.

## 돌리기

저장소 루트에서:

```sh
make extra-test   # 21 checks, 0 failures
make extra        # 측정(약 15초) → results/bm_rules.csv → 그래프·summary.md
```

본 실험의 `results/results.csv`가 있으면 요약 표와 `time-m256.svg`에 단순 비교 시간을 기준선으로 함께 싣는다.

## 결과 (n = 10⁶)

![2글자 규칙](results/rule-share-binary.svg)
![영어 규칙](results/rule-share-english.svg)
![시간](results/time-m256.svg)
![2글자 이동](results/shift-binary.svg)
![영어 이동](results/shift-english.svg)

**1. 어떤 규칙이 이동을 정하는지는 알파벳 크기가 결정한다.**

| `bmFull`에서 이동을 정한 규칙 (잘라낸 패턴) | 나쁜 문자 승 | 착한 접미사 승 | 동점 |
|---|---:|---:|---:|
| 2글자 (m = 4…256) | **0%** | 11–50% | 50–89% |
| DNA (m = 4…256) | 50–62% | 7–25% | 25–31% |
| 영어 (m = 4…256) | **90–96%** | 3–6% | 1–5% |
| 최악 aⁿ | 0% | 0% | 100% (둘 다 1칸) |

2글자에서는 나쁜 문자 규칙이 **한 번도** 착한 접미사 규칙보다 멀리 가지 못했다. 어떤 글자든 패턴 끝
근처에 있으니 나쁜 문자 규칙은 거의 못 민다. 영어에서는 반대로 나쁜 문자 규칙이 거의 모든 이동을 정했다.

**2. 규칙 하나만 쓰면, 맞지 않는 입력에서 크게 무너진다.**

| n = 10⁶, m = 256, 잘라낸 패턴 | BM 전체 | 나쁜 문자만 | 착한 접미사만 | Horspool | 단순 비교 (본 실험) |
|---|---:|---:|---:|---:|---:|
| 2글자: 평균 이동 / 시간 | 9.4칸 / 0.78 ms | **1.0칸 / 7.06 ms** | 9.4칸 / 0.77 ms | 1.5칸 / 5.62 ms | 4.66 ms |
| 영어: 평균 이동 / 시간 | 35.0칸 / 0.12 ms | 34.3칸 / 0.14 ms | **1.9칸 / 0.99 ms** | 31.9칸 / 0.11 ms | 0.70 ms |

- 2글자에서 나쁜 문자 규칙만 쓰면 m = 256에서 평균 1칸밖에 못 밀고 비교/n = 2.0이 되어 **단순 비교보다
  1.5배 느렸다** (m = 64 이상에서 단순 비교보다 느림). m = 256에서는 Horspool도 단순 비교보다 느렸다.
- 영어에서 착한 접미사 규칙만 쓰면 평균 1–2.5칸밖에 못 밀어, m = 4·64·256에서 **단순 비교보다도 느렸다.**

**3. 가장 빠른 변형은 입력마다 다르고, BM 전체가 1등인 경우는 드물다.**

전체 128조합에서 가장 빠른 변형: 착한 접미사만 56, Horspool 39, BM 전체 33, 나쁜 문자만 0.
n = 10⁶에서 2글자는 8조합 모두 착한 접미사만, 영어는 8조합 모두 Horspool이 가장 빨랐다. BM 전체는
"두 규칙을 계산해 비교"하는 비용 때문에, 그 입력에 맞는 규칙 하나만 쓰는 판보다 조금씩 느리다
(예: 영어 m = 256에서 0.12 ms vs Horspool 0.11 ms). n = 10⁶에서 BM 전체가 1등인 8조합 중 7개는
두 규칙 모두 1칸씩만 미는 최악 입력이었다.

**4. 메모리:** 나쁜 문자 표는 m과 무관하게 2,048 B(256칸 × 8 B), 착한 접미사 표는 16m B다.
m = 256에서는 착한 접미사 쪽이 더 크다(4,096 B).

## 본 실험의 해석과의 관계

본 실험 보고서 5장의 H2 해석("2글자에서 BM이 빠른 것은 착한 접미사 규칙 덕분")은 이 실험으로
**확인되었다**: 2글자에서 나쁜 문자 규칙의 몫은 0%이고, 착한 접미사 규칙만으로 BM 전체와 같은 이동·
같은 속도가 나온다. 반대로 "나쁜 문자 규칙만 쓰는 판(Horspool)이라면 이점이 사라졌을 것"이라는
예상은 "사라지는 정도가 아니라 단순 비교보다 느려진다"로 더 강하게 확인되었다.

## 파일

```plaintext
extra/bm_rules/
├── README.md           # 이 문서
├── bm_variants.h · .c  # 변형 넷 (출처·수정 내역은 파일 머리 주석)
├── test_bm_rules.c     # 정확성 + 본 실험 BM과 동일성 검사
├── bm_rules_bench.c    # 측정 → CSV
├── plot_rules.py       # CSV → SVG 그래프 + summary.md
└── results/            # bm_rules.csv · env.txt · summary.md · *.svg
```

## 출처

| 파일 | 구분 | 출처 · 고친 곳 |
|---|---|---|
| `bm_variants.c`의 `preBmBc` · `suffixes` · `preBmGs` · `bmFull` | **가져와 수정** | C. Charras & T. Lecroq, *Exact String Matching Algorithms*, Boyer-Moore 장 (<https://www-igm.univ-mlv.fr/~lecroq/string/node14.html>). 고친 곳은 `src/boyer_moore.c`와 같은 7가지 + `bmFull`에 규칙 집계 추가 (`[수정] 8`) |
| `bm_variants.c`의 `horspool` | **가져와 수정** | 같은 책 Horspool 장 (<https://www-igm.univ-mlv.fr/~lecroq/string/node18.html>). 원본의 `memcmp`를 비교 횟수를 셀 수 있는 루프로 풀어 씀 (`[수정] 9`), 그 밖에 공통 수정 |
| `bm_variants.c`의 `bmBadCharOnly` · `bmGoodSuffixOnly` | 직접 작성 | BM 함수에서 이동 규칙 하나를 뺀 판 |
| `test_bm_rules.c` · `bm_rules_bench.c` · `plot_rules.py` | 직접 작성 | 측정 방식은 본 실험 `bench/bench.c`와 같게 맞춤 |
| 그래프 도구 `tools/svgchart.py` | 가져와 수정 | 과제1 샘플(lec-algorithm/hw1-sample-2026). 이 실험 때문에 한글 범례 간격을 고침 (`[수정] 4`) |

알고리즘 원 논문: R. N. Horspool, "Practical fast searching in strings", *Software: Practice and Experience* 10(6), 1980.
