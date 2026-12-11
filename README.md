# 부분 문자열 검색, 세 방식은 어디서 갈리는가

2026-2 **고급알고리즘** 개인프로젝트 · 2026193015 김지성

길이 n인 텍스트 T에서 길이 m인 패턴 P가 나타나는 **모든 시작 위치**(겹치는 출현 포함)를
찾는 문제를, **단순 비교 · KMP · 보이어-무어** 세 방식으로 풀고 **같은 언어(C11)·같은
입력·같은 시계·같은 정확성 검사**로 비교한다.

- 측정 요약 (자동 생성): [results/summary.md](results/summary.md)
- 보고서: [report/REPORT.md](report/REPORT.md) · 제출용 PDF [report/REPORT.pdf](report/REPORT.pdf) (`sh tools/pdf/build_pdf.sh`로 다시 만듦)
- 원본 측정값: [results/results.csv](results/results.csv) · 측정 환경: [results/env.txt](results/env.txt)
- 보조 실험 (본 실험과 별개): [extra/bm_rules/README.md](extra/bm_rules/README.md) — 보이어-무어의 두 규칙을 따로 잼
- 측정 방식 검증 실험: [extra/timing_check/README.md](extra/timing_check/README.md) — 작은 n의 시간이 분기 예측 때문에 낮게 재였음을 확인

## 빠르게 돌려 보기

컨테이너(아래 [환경](#환경)) 안에서, **저장소 루트**에서 친다.

```sh
make test          # 유닛 테스트 39개 — 세 방식의 정확성과 비교 카운터 검사
make run           # n = 10^6 조합의 비교 표 (약 30초)
make all-results   # 전체 측정 → CSV → 그래프·요약 표 (약 1분)
```

`make run` 결과 일부:

```console
[english / random]  n = 1000000, m = 256
algo            time(us)       compares      cmp/n  extra(B)   matches   ok
naive             876.00        1017204      1.017         0         0  yes
kmp               559.34        1017730      1.018      2048         0  yes
boyerMoore         65.40          11237      0.011      6144         0  yes
```

## 명령 모음

| 명령 | 하는 일 | 결과물 |
| --- | --- | --- |
| `make test` | 유닛 테스트 (손으로 답을 적은 경우 + 무작위 900회 + 카운터 검사) | 화면 |
| `make run` | 사람이 읽는 표 (n = 10⁶). `./bench/bench.out --all`이면 모든 n | 화면 |
| `make bench` | 본 실험 128조합 × 3방식 + 보조 실험, 각 10회 중앙값 | `results/results.csv`, `results/env.txt` |
| `make bench-nocount` | 비교 카운터를 **빼고** 빌드해 시간만 다시 잼 | `results/results_nocount.csv` |
| `make reproduce` | 측정을 한 번 더 돌려 첫 측정과 견줌 | `results/reproduce.txt` |
| `make charts` | CSV로 그래프와 요약 표를 만듦 (측정은 다시 하지 않음) | `results/*.svg`, `results/summary.md` |
| `make data` | 측정에 쓰인 입력을 파일로 꺼냄 (약 5MB, 커밋하지 않음) | `data/generated/` |
| `make loc` | 방식별 코드 줄 수 (구현 난이도) | 화면 |
| `make extra-timing` | 측정 방식 검증: 같은 텍스트 반복 vs 서로 다른 텍스트 | `extra/timing_check/results/` |
| `make extra-test` · `make extra` | 보조 실험: 보이어-무어 규칙별 변형의 테스트 · 측정 | `extra/bm_rules/results/` |
| `make clean` | 빌드 산출물 정리 | |

측정 프로그램을 직접 부를 수도 있다.

```sh
./bench/bench.out --csv --reps 10 > my_results.csv
```

## 무엇을 어떻게 재나 (중간 제출 7장)

| 기준 | 무엇을 | 어떻게 |
| --- | --- | --- |
| 속도 ① 시간 | 한 번 호출 = **전처리 + 검색** | `clock_gettime(CLOCK_MONOTONIC)`, 10회 **중앙값**. 작은 n은 같은 호출을 `max(1, 10⁶/n)`번 연달아 돌려 나눔 (n으로만 정해져 세 방식이 같음) |
| 속도 ② 비교 횟수 | 문자 비교 한 번마다 +1 (전처리·검색 따로) | `src/search.h`의 `COUNT_CMP` 매크로. **환경과 무관**해 어디서 돌려도 같은 값 |
| 메모리 | 전처리 테이블로 `malloc`한 바이트 | 구현이 잡은 크기를 직접 기록 (출력 배열은 셋이 같아 제외) |
| 입력에 따른 변화 | n, m, 알파벳 크기를 바꿀 때 추세 | log–log 최소제곱 **기울기**로 증가 차수 추정 (`tools/plot.py`) |
| 구현 난이도 | 주석·빈 줄을 뺀 코드 줄 수 | `tools/loc.py` |
| 정확성 | 세 방식의 위치 목록 | **매 조합마다** 표준 라이브러리 `strstr`을 한 칸씩 밀며 반복한 결과와 비교. 하나라도 다르면 종료 코드 1 |

공정하게 재려고 한 것

- 입력은 조합마다 한 번 만들고 세 방식이 **같은 버퍼**를 읽는다.
- 측정 전에 방식마다 한 번씩 돌려 데운다 (이때 정확성도 검사).
- 반복마다 방식의 **실행 순서를 돌린다** (순서 편향 제거).
- 비교 카운터 자체가 시간에 끼는 영향은 `make bench-nocount`로 따로 확인했다.

## 실험 설계 (중간 제출 8장)

| 항목 | 값 |
| --- | --- |
| 텍스트 | 무작위 2글자 `{0,1}` · 무작위 DNA `{A,C,G,T}` · 영어 원문(Moby Dick 앞 n바이트) · 최악 `aⁿ` |
| 패턴 | 텍스트에서 잘라낸 것(반드시 출현) / 무작위 생성(거의 미출현). 최악 입력에서는 `aᵐ⁻¹b`(꼬리에서 어긋남) / `baᵐ⁻¹`(머리에서 어긋남) |
| n | 10³, 10⁴, 10⁵, 10⁶ |
| m | 4, 16, 64, 256 |
| 조합 | 4 입력 × 4 n × 4 m × 2 패턴 = **128 조합 × 3 방식** |
| 보조 실험 | `T = aⁿ, P = aᵐ` (모든 위치가 출현) — 보이어-무어의 최악 |
| 반복 | 조합마다 10회 → 중앙값 (최소·최대도 CSV에 기록) |
| 난수 | 직접 구현한 xorshift64\*, 씨앗 고정 (`rand()`는 libc마다 수열이 달라 쓰지 않음) |
| 언어·빌드 | C11, `gcc -std=c11 -Wall -Wextra -O2` |

## 숫자를 다시 얻을 수 있는가

`make reproduce`로 같은 측정을 두 번 돌려 견준 결과 ([results/reproduce.txt](results/reproduce.txt)):

- 비교 횟수·메모리·출현 수·정확성: 432행 중 **다른 행 0개** — 어느 기계에서 돌려도 같다.
- 시간: 두 측정의 비율 중앙값 1.007, 5–95% 구간 0.88–1.18 (n ≥ 10⁵). **가장 빠른 방식은 144조합 중
  141조합에서 같았다** (측정: Intel Core i5-1240P 노트북, [env.txt](results/env.txt)).
- 다른 기계(클라우드 Intel Xeon, gcc 13.3)에서 돌려도 비교 횟수·메모리·출현 수는 432행 전부 같았다.
- 시간은 기계마다 다르므로 직접 돌릴 때는 다른 프로그램을 끄고 `make all-results`를 친다.

## 저장소 구조

```plaintext
.
├── src/                      # 검색 구현 (공통 인터페이스로 묶임)
│   ├── search.h · search.c   # 공통 인터페이스 SearchAlgorithm, 구현 표, 비교 카운터 매크로
│   ├── naive.c               # 단순 비교
│   ├── kmp.c                 # KMP
│   ├── boyer_moore.c         # 보이어-무어 (나쁜 문자 + 착한 접미사)
│   └── inputs.h · inputs.c   # 입력 생성 (xorshift64*, 고정 씨앗)
├── bench/bench.c             # 측정: 시간·비교·메모리·정확성 → 표 또는 CSV
├── tests/test_search.c       # 유닛 테스트 (표준 C만)
├── data/
│   ├── moby_dick.txt         # 영어 원문 (NLTK의 Project Gutenberg 말뭉치판, 저작권 만료)
│   └── gen_data.c            # 측정 입력을 파일로 꺼내는 프로그램
├── tools/
│   ├── plot.py               # CSV → SVG 그래프 + results/summary.md
│   ├── svgchart.py           # SVG 그리기 도구 (과제1 샘플에서 가져와 수정)
│   ├── compare_runs.py       # 두 측정 비교 (재현성)
│   ├── loc.py                # 코드 줄 수
│   ├── render_capture.py     # 실행 출력(.txt) → 터미널 모양 이미지(.png)
│   ├── pdf/                  # 보고서 PDF 만들기 (build_pdf.sh, report.css)
│   └── env.sh                # 측정 환경 기록
├── results/                  # 측정 CSV · 그래프 · 요약 표
├── report/
│   ├── REPORT.md · REPORT.pdf # 보고서 (PDF는 tools/pdf/build_pdf.sh로 생성)
│   └── screens/              # 실행 화면: 출력 원문(.txt)과 그것을 옮긴 이미지(.png)
├── extra/bm_rules/           # 보조 실험: 보이어-무어 두 규칙 분리 (자체 README·결과)
├── extra/timing_check/       # 측정 방식 검증 실험 (자체 README·결과)
├── Makefile
└── Dockerfile · compose.yml · .devcontainer/ · .vscode/   # 실습 환경 (algorithm-env 템플릿)
```

## 직접 쓴 코드와 가져온 코드

과제 규정("남의 코드는 출처를 적고 어디를 고쳤는지 밝힌다")에 따라 구분한다.
가져온 파일은 파일 맨 위 주석에 출처와 고친 곳을 적었다.

| 파일 | 구분 | 출처 · 고친 곳 |
| --- | --- | --- |
| `src/naive.c` | 직접 작성 | |
| `src/kmp.c` | 직접 작성 | CLRS 3판 32.4절 의사코드의 흐름을 참고해 C로 새로 씀 (0-기반 색인, 비교 카운터) |
| `src/boyer_moore.c` | **가져와 수정** | C. Charras & T. Lecroq, *Exact String Matching Algorithms*, Boyer-Moore 장의 C 코드 (<https://www-igm.univ-mlv.fr/~lecroq/string/node14.html>). 고친 곳 7가지(표 malloc·메모리 기록, `unsigned char` 색인, `ptrdiff_t`, 변수 초기화, 출력 배열, 비교 카운터, 인자 순서)를 `[수정]` 주석으로 표시 |
| `src/search.h` · `search.c` | 직접 작성 | 구현 표 방식은 과제1 샘플 `src/sort.h`의 구조를 따름 (코드는 새로 씀) |
| `src/inputs.*` | 직접 작성 | xorshift64\* 의 상수는 Vigna(2014) 논문 값 |
| `bench/bench.c` · `tests/test_search.c` · `data/gen_data.c` | 직접 작성 | |
| `tools/plot.py` · `compare_runs.py` · `loc.py` · `env.sh` · `render_capture.py` · `pdf/*` | 직접 작성 | |
| `tools/svgchart.py` | **가져와 수정** | [lec-algorithm/hw1-sample-2026](https://github.com/lec-algorithm/hw1-sample-2026) `tools/svgchart.py`. 계열 이름·색, 기울기 계산(양 끝점 → 최소제곱), x축 눈금 형식, 한글 범례 간격을 고치고, 그래프별 선 모양·그리는 순서를 정하는 인자를 추가함 (`[수정]` 주석) |
| `extra/timing_check/*` | 직접 작성 | 측정 방식 검증 실험. 세 방식·입력 생성은 `src/`의 것을 그대로 씀 |
| `extra/bm_rules/*` | 일부 가져와 수정 | 보조 실험. Charras & Lecroq의 BM·Horspool 코드를 가져와 수정한 부분과 직접 쓴 부분의 구분은 [extra/bm_rules/README.md](extra/bm_rules/README.md)의 출처 표 |
| `Makefile` | 일부 가져옴 | 샘플 Makefile의 뼈대와 `%.out` 규칙. 측정·그래프 목표는 새로 씀 |
| `Dockerfile` · `compose.yml` · `.devcontainer/` · `.vscode/` · `.gitignore` | 가져옴 | `algorithm-env` 템플릿(과제1 샘플과 같음) 그대로 |

라이브러리: C 표준 라이브러리(`strstr`, `memcmp`, `malloc`, `clock_gettime`)와 Python 표준
모듈만 쓴다. `strstr`은 **정답 확인용**으로만 쓰고 비교 대상에는 넣지 않았다.

## 데이터 출처

- `data/moby_dick.txt` — Herman Melville, *Moby Dick* (1851). NLTK Data의 "Project Gutenberg Selections"
  말뭉치(`gutenberg`)에 실린 `melville-moby_dick.txt`를 바이트 그대로 썼다 (1,242,990바이트, 순수 ASCII).
  NLTK가 Project Gutenberg의 머리말(라이선스 안내)과 끝 줄을 지운 판이라 gutenberg.org 원본과 같지 않다.
  저작권 만료. <https://www.nltk.org/nltk_data/>
- 나머지 입력은 모두 `src/inputs.c`가 고정 씨앗으로 생성한다. 개인정보가 든 데이터는 없다.

## 환경

[`algorithm-env`](https://github.com/lec-algorithm/hw1-sample-2026) 템플릿의 컨테이너를 그대로 쓴다
(gcc · make · python3).

**Codespaces**: 저장소에서 **Code → Codespaces → Create codespace on main**. 뜬 VS Code
터미널에서 바로 `make test`.

**로컬 (Docker)**:

```sh
git clone https://github.com/<계정>/<저장소>.git
cd <저장소>
docker compose up -d
docker compose exec lab bash
make test && make all-results
```

**Docker 없이**: gcc(C11 지원)·make·python3만 있으면 같은 명령이 돈다 (Linux·macOS).

## 규약

- 실행 파일은 `*.out`으로 만들고 `.gitignore`가 걸러낸다.
- 외부 라이브러리를 쓰지 않는다. 테스트도 프레임워크 없이 표준 C로 쓴다.
- 함수 이름은 camelCase를 쓴다.
