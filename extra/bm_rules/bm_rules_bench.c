/* 보조 실험 측정 — 보이어-무어 규칙별 변형 넷을 본 실험과 같은 조건으로 잰다. (직접 작성)
 *
 *   make extra          측정 → extra/bm_rules/results/bm_rules.csv → 그래프·요약
 *   ./extra/bm_rules/bm_rules_bench.out [--reps N]   CSV를 표준 출력으로
 *
 * 본 실험(bench/bench.c)과 같게 맞춘 것
 *   - 입력: src/inputs.c의 같은 함수·같은 씨앗 → 128조합이 본 실험과 바이트 단위로 같다
 *   - 시간: CLOCK_MONOTONIC, 10회 중앙값, 작은 n은 max(1, 10^6/n)번 묶어 잼, 반복마다 순서 회전
 *   - 비교 횟수: src/search.h의 COUNT_CMP
 *   - 정확성: 매 조합 strstr 반복 결과와 대조
 * 더 재는 것
 *   - 이동 횟수, 평균 이동 칸 수
 *   - bmFull에서 나쁜 문자 / 착한 접미사 / 동점 중 무엇이 이동을 정했는지
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "bm_variants.h"
#include "inputs.h"

#define MAX_REPS 101
#define MAX_V 8

static const size_t NS[] = {1000, 10000, 100000, 1000000};
static const size_t MS[] = {4, 16, 64, 256};
static volatile size_t sink;
static int failures = 0;

static double nowNs(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}

static int cmpDouble(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static size_t oracle(const char *textZ, const char *patZ, size_t n, size_t m, size_t *out) {
    size_t found = 0;
    if (m == 0 || m > n) {
        return 0;
    }
    for (const char *p = textZ; (p = strstr(p, patZ)) != NULL; p++) {
        out[found++] = (size_t)(p - textZ);
    }
    return found;
}

static void measure(const char *textKey, const char *patKey, const char *text, size_t n,
                    const char *pat, size_t m, int reps) {
    size_t *want = malloc((n + 1) * sizeof(size_t)), *got = malloc((n + 1) * sizeof(size_t));
    size_t wantCount = oracle(text, pat, n, m, want);
    size_t inner = n >= 1000000 ? 1 : 1000000 / n;
    double times[MAX_V][MAX_REPS];
    SearchStats st[MAX_V];
    RuleStats rs[MAX_V];
    int correct[MAX_V];

    for (size_t v = 0; v < BM_VARIANT_COUNT; v++) {
        size_t c = BM_VARIANTS[v].search(text, n, pat, m, got, &st[v], &rs[v]);
        correct[v] = c == wantCount && (c == 0 || memcmp(got, want, c * sizeof(size_t)) == 0);
        if (!correct[v]) {
            failures++;
            fprintf(stderr, "틀림: %s %s/%s n=%zu m=%zu\n", BM_VARIANTS[v].name, textKey, patKey, n, m);
        }
    }
    for (int r = 0; r < reps; r++) {
        for (size_t k = 0; k < BM_VARIANT_COUNT; k++) {
            size_t v = (k + (size_t)r) % BM_VARIANT_COUNT;
            SearchStats s;
            RuleStats q;
            double t0 = nowNs();
            for (size_t it = 0; it < inner; it++) {
                sink += BM_VARIANTS[v].search(text, n, pat, m, got, &s, &q);
            }
            times[v][r] = (nowNs() - t0) / (double)inner;
        }
    }
    for (size_t v = 0; v < BM_VARIANT_COUNT; v++) {
        qsort(times[v], (size_t)reps, sizeof(double), cmpDouble);
        double med = (reps % 2) ? times[v][reps / 2] : (times[v][reps / 2 - 1] + times[v][reps / 2]) / 2;
        uint64_t total = st[v].preCompares + st[v].searchCompares;
        double avgShift = rs[v].shifts ? (double)rs[v].shiftSum / (double)rs[v].shifts : 0.0;
        printf("%s,%s,%zu,%zu,%s,%d,%.1f,%llu,%.4f,%llu,%.3f,%llu,%llu,%llu,%llu,%zu,%zu,%d\n",
               textKey, patKey, n, m, BM_VARIANTS[v].name, reps, med,
               (unsigned long long)total, (double)total / (double)n,
               (unsigned long long)rs[v].shifts, avgShift,
               (unsigned long long)rs[v].bcWins, (unsigned long long)rs[v].gsWins,
               (unsigned long long)rs[v].ties, (unsigned long long)rs[v].matchShifts,
               st[v].extraBytes, st[v].matches, correct[v]);
    }
    free(want);
    free(got);
}

int main(int argc, char **argv) {
    int reps = 10;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) {
            reps = atoi(argv[++i]);
        }
    }
    if (reps < 1 || reps > MAX_REPS) {
        fprintf(stderr, "--reps는 1..%d\n", MAX_REPS);
        return 2;
    }
    size_t engLen = 0;
    char *english = loadEnglish("data/moby_dick.txt", &engLen);
    if (english == NULL) {
        fprintf(stderr, "data/moby_dick.txt를 읽지 못했다. 저장소 루트에서 실행하자.\n");
        return 2;
    }
    char *text = malloc(1000001);
    char pat[257];

    printf("text,pattern,n,m,variant,reps,median_ns,total_compares,compares_per_n,"
           "shifts,avg_shift,bc_wins,gs_wins,ties,match_shifts,extra_bytes,matches,correct\n");
    for (int t = 0; t < TEXT_KIND_COUNT; t++) {
        for (size_t ni = 0; ni < 4; ni++) {
            size_t n = NS[ni];
            makeText(text, n, (TextKind)t, comboSeed((TextKind)t, n, 0, 0), english, engLen);
            text[n] = '\0';
            for (size_t mi = 0; mi < 4; mi++) {
                size_t m = MS[mi];
                for (int p = 0; p < PATTERN_KIND_COUNT; p++) {
                    makePattern(pat, m, (TextKind)t, (PatternKind)p, text, n,
                                comboSeed((TextKind)t, n, m, (PatternKind)p));
                    pat[m] = '\0';
                    measure(textKindKey((TextKind)t), patternKindKey((TextKind)t, (PatternKind)p),
                            text, n, pat, m, reps);
                }
            }
        }
    }
    free(text);
    free(english);
    fprintf(stderr, "정확성: %s (불일치 %d건)\n", failures ? "실패" : "모두 일치", failures);
    return failures ? 1 : 0;
}
