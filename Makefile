# 빌드·테스트·측정을 한 단어로 돌리기 위한 Makefile.
# 컨테이너 안에서 실행한다 (docker compose exec lab bash). 저장소 루트에서 친다.
#
#   make test           유닛 테스트 (세 방식 × 정확성·카운터 검사)
#   make run            사람이 읽는 비교 표 (n = 10^6 조합)
#   make bench          모든 측정(128조합 × 3방식 + 보조 실험)을 results/results.csv로
#   make bench-nocount  비교 카운터를 빼고 빌드해 시간만 다시 잰다 → results/results_nocount.csv
#   make charts         results/*.csv로 그래프(SVG)와 요약 표(results/summary.md)를 만든다
#   make data           측정에 쓰는 입력을 data/generated/에 파일로 꺼낸다
#   make loc            구현 난이도: 방식별 코드 줄 수 (주석·빈 줄 제외)
#   make reproduce      측정을 한 번 더 돌려 results/results_run2.csv와 첫 측정을 견준다
#   make all-results    bench → bench-nocount → charts 를 한 번에
#   make clean          빌드 산출물 정리
#
# 실행 파일은 `*.out`으로 만든다. .gitignore가 그것만 걸러낸다.
# (이 파일의 뼈대와 %.out 규칙은 lec-algorithm/hw1-sample-2026의 Makefile에서 가져왔고,
#  아래 검색 프로젝트용 목표들은 새로 작성했다.)

CC ?= gcc
# 중간 제출 8장: C11, gcc -O2
CFLAGS ?= -std=c11 -Wall -Wextra -O2
DEBUGFLAGS ?= -std=c11 -Wall -Wextra -g -O0

SEARCH_SRC = src/search.c src/naive.c src/kmp.c src/boyer_moore.c src/inputs.c
SEARCH_HDR = src/search.h src/inputs.h

.PHONY: all run test bench bench-nocount reproduce charts data loc all-results debug clean

all: test

test: tests/test_search.out
	@./tests/test_search.out

run: bench/bench.out
	@./bench/bench.out

bench: bench/bench.out
	@mkdir -p results
	@sh tools/env.sh > results/env.txt
	./bench/bench.out --csv > results/results.csv
	@echo "results/results.csv 저장 ($$(wc -l < results/results.csv)줄)"

bench-nocount: bench/bench_nocount.out
	@mkdir -p results
	./bench/bench_nocount.out --csv > results/results_nocount.csv
	@echo "results/results_nocount.csv 저장"

reproduce: bench/bench.out
	./bench/bench.out --csv > results/results_run2.csv
	@python3 tools/compare_runs.py results/results.csv results/results_run2.csv | tee results/reproduce.txt

charts:
	@python3 tools/plot.py

data: data/gen_data.out
	@./data/gen_data.out

loc:
	@python3 tools/loc.py

all-results: bench bench-nocount charts

bench/bench.out: bench/bench.c $(SEARCH_SRC) $(SEARCH_HDR)
	$(CC) $(CFLAGS) -Isrc -o $@ bench/bench.c $(SEARCH_SRC)

# 같은 코드를 -DNO_COUNT로: COUNT_CMP가 빈 매크로가 되어 비교 카운터가 사라진다.
bench/bench_nocount.out: bench/bench.c $(SEARCH_SRC) $(SEARCH_HDR)
	$(CC) $(CFLAGS) -DNO_COUNT -Isrc -o $@ bench/bench.c $(SEARCH_SRC)

tests/test_search.out: tests/test_search.c $(SEARCH_SRC) $(SEARCH_HDR)
	$(CC) $(CFLAGS) -Isrc -o $@ tests/test_search.c $(SEARCH_SRC)

data/gen_data.out: data/gen_data.c src/inputs.c src/inputs.h
	$(CC) $(CFLAGS) -Isrc -o $@ data/gen_data.c src/inputs.c

debug: bench/bench.debug.out

bench/bench.debug.out: bench/bench.c $(SEARCH_SRC) $(SEARCH_HDR)
	$(CC) $(DEBUGFLAGS) -Isrc -o $@ bench/bench.c $(SEARCH_SRC)

# VS Code의 "C 디버그 (현재 파일)"·▶ 버튼이 부르는 일반 규칙 (샘플에서 가져옴).
# 열린 파일이 tests/나 bench/에 있으면 src/의 구현을 함께 링크하도록 고쳤다.
%.out: %.c
	$(CC) $(CFLAGS) -Isrc -I$(@D) -o $@ $< $(SEARCH_SRC)

%.debug.out: %.c
	$(CC) $(DEBUGFLAGS) -Isrc -I$(@D) -o $@ $< $(SEARCH_SRC)

clean:
	rm -f src/*.out tests/*.out bench/*.out data/*.out extra/bm_rules/*.out extra/timing_check/*.out

# ---------------------------------------------------------------------------
# 보조 실험: 보이어-무어의 두 규칙 분리 (extra/bm_rules/, 본 실험과 별개)
#   make extra-test   변형 네 개의 정확성 + 본 실험 boyerMoore와 같은지
#   make extra        측정 → extra/bm_rules/results/bm_rules.csv → 그래프·요약
# 본 실험 코드(src/의 세 방식)는 바꾸지 않고, 입력 생성·카운터만 함께 쓴다.
# ---------------------------------------------------------------------------
EXTRA_DIR = extra/bm_rules
EXTRA_SRC = $(EXTRA_DIR)/bm_variants.c $(SEARCH_SRC)
EXTRA_HDR = $(EXTRA_DIR)/bm_variants.h $(SEARCH_HDR)

.PHONY: extra extra-test

extra-test: $(EXTRA_DIR)/test_bm_rules.out
	@./$(EXTRA_DIR)/test_bm_rules.out

extra: $(EXTRA_DIR)/bm_rules_bench.out
	@mkdir -p $(EXTRA_DIR)/results
	@sh tools/env.sh > $(EXTRA_DIR)/results/env.txt
	./$(EXTRA_DIR)/bm_rules_bench.out > $(EXTRA_DIR)/results/bm_rules.csv
	@python3 $(EXTRA_DIR)/plot_rules.py

$(EXTRA_DIR)/test_bm_rules.out: $(EXTRA_DIR)/test_bm_rules.c $(EXTRA_SRC) $(EXTRA_HDR)
	$(CC) $(CFLAGS) -Isrc -I$(EXTRA_DIR) -o $@ $(EXTRA_DIR)/test_bm_rules.c $(EXTRA_SRC)

$(EXTRA_DIR)/bm_rules_bench.out: $(EXTRA_DIR)/bm_rules_bench.c $(EXTRA_SRC) $(EXTRA_HDR)
	$(CC) $(CFLAGS) -Isrc -I$(EXTRA_DIR) -o $@ $(EXTRA_DIR)/bm_rules_bench.c $(EXTRA_SRC)

# ---------------------------------------------------------------------------
# 측정 방식 검증 실험 (extra/timing_check/): 작은 n을 같은 텍스트로 반복해 재는
# 본 실험의 방식이 분기 예측 때문에 시간을 낮게 재는지 확인한다.
#   make extra-timing   측정 → extra/timing_check/results/ (약 10초)
# ---------------------------------------------------------------------------
TIMING_DIR = extra/timing_check

.PHONY: extra-timing

extra-timing: $(TIMING_DIR)/timing_check.out
	@mkdir -p $(TIMING_DIR)/results
	@sh tools/env.sh > $(TIMING_DIR)/results/env.txt
	./$(TIMING_DIR)/timing_check.out > $(TIMING_DIR)/results/timing_check.csv
	@python3 $(TIMING_DIR)/plot_timing.py

$(TIMING_DIR)/timing_check.out: $(TIMING_DIR)/timing_check.c $(SEARCH_SRC) $(SEARCH_HDR)
	$(CC) $(CFLAGS) -Isrc -o $@ $(TIMING_DIR)/timing_check.c $(SEARCH_SRC)
