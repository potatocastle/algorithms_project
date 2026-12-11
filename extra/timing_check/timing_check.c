/* 측정 방식 검증 실험 — 직접 작성. 설명은 extra/timing_check/README.md.
 *
 * 질문: 본 실험(bench/bench.c)은 작은 n을 잴 때 "같은 텍스트"로 같은 호출을 10^6/n번
 *       반복한다. 그러면 CPU의 분기 예측기가 그 텍스트의 비교 결과 순서를 외워서
 *       작은 n이 실제보다 빠르게 재이는 것은 아닌가?
 *
 * 방법: n과 반복 총량(10^6 / n 번 호출)은 그대로 두고, 반복할 때 텍스트를
 *       K개의 서로 다른 텍스트 중에서 돌아가며 쓴다 (K = 1이면 본 실험과 같음).
 *       K개 텍스트가 차지하는 메모리 K·n은 최대 1 MB로, 이 PC의 L2 캐시(1.25 MB)
 *       안에 머문다. 그래서 K를 키워 시간이 늘면 캐시가 아니라 분기 예측 때문이다.
 *       K·n ≤ 48 KB(L1 캐시) 구간에서도 늘면 더욱 확실하다.
 *
 * 추가로: n = 10^5를 K = 10개로 돌리면 메모리 1 MB, 한 번 호출이 10^5이다. 이것을
 *       본 실험의 n = 10^6 (메모리 1 MB, 한 번 호출)과 견줘 영어에서 n = 10^6만 튀는
 *       이유가 "메모리 크기"인지 "한 번만 호출"인지 가른다.
 *
 * 텍스트·패턴 생성, 비교 카운터, 세 방식은 본 실험(src/)의 것을 그대로 쓴다.
 * 패턴은 첫 번째 텍스트에서 잘라낸다(본 실험의 "잘라낸 패턴"과 같은 씨앗).
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "inputs.h"
#include "search.h"

#define REPS 10
#define TOTAL 1000000u /* 반복 총량: 호출 수 × n = 10^6 글자 (본 실험과 같음) */

static volatile size_t sink;

static double nowNs(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}

static int cmpDouble(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* K개 텍스트를 buf에 이어 붙여 만든다. 영어는 원문에서 겹치지 않는 n바이트 조각 K개. */
static int makeTexts(char *buf, size_t n, size_t K, TextKind kind, const char *eng, size_t engLen) {
    for (size_t k = 0; k < K; k++) {
        char *t = buf + k * (n + 1);
        if (kind == TEXT_ENGLISH) {
            if ((k + 1) * n > engLen) {
                return 0;
            }
            memcpy(t, eng + k * n, n);
        } else {
            /* k = 0은 본 실험과 같은 씨앗, 나머지는 다른 씨앗 */
            makeText(t, n, kind, comboSeed(kind, n, 0, 0) + k * 7919u, NULL, 0);
        }
        t[n] = '\0';
    }
    return 1;
}

static size_t oracle(const char *t, const char *p, size_t m, size_t *out) {
    size_t c = 0;
    for (const char *q = t; (q = strstr(q, p)) != NULL; q++) {
        out[c++] = (size_t)(q - t);
    }
    (void)m;
    return c;
}

static int failures = 0;

static void run(TextKind kind, size_t n, size_t m, size_t K, const char *eng, size_t engLen) {
    size_t calls = TOTAL / n;
    char *buf = malloc(K * (n + 1));
    size_t *out = malloc((n + 1) * sizeof(size_t)), *want = malloc((n + 1) * sizeof(size_t));
    char pat[300];
    if (!makeTexts(buf, n, K, kind, eng, engLen)) {
        fprintf(stderr, "텍스트 생성 실패\n");
        exit(2);
    }
    makePattern(pat, m, kind, PATTERN_EXTRACT, buf, n, comboSeed(kind, n, m, PATTERN_EXTRACT));
    pat[m] = '\0';

    for (size_t a = 0; a < SEARCH_ALGORITHM_COUNT; a++) {
        /* 정확성 + 한 바퀴(K개 텍스트) 동안의 비교 횟수 */
        uint64_t cmpCycle = 0;
        for (size_t k = 0; k < K; k++) {
            const char *t = buf + k * (n + 1);
            SearchStats st;
            size_t got = SEARCH_ALGORITHMS[a].search(t, n, pat, m, out, &st);
            size_t w = oracle(t, pat, m, want);
            if (got != w || (w && memcmp(out, want, w * sizeof(size_t)) != 0)) {
                failures++;
                fprintf(stderr, "틀림: %s %s n=%zu K=%zu\n", SEARCH_ALGORITHMS[a].name, textKindKey(kind), n, K);
            }
            cmpCycle += st.preCompares + st.searchCompares;
        }
        /* 호출 calls번이 비교한 총량 (K로 나눠떨어지지 않으면 앞쪽 텍스트가 한 번 더 쓰임) */
        uint64_t totalCmp = 0;
        for (size_t c = 0; c < calls; c++) {
            if (c % K == 0 && c + K <= calls) {
                totalCmp += cmpCycle;
                c += K - 1;
                continue;
            }
            SearchStats st;
            SEARCH_ALGORITHMS[a].search(buf + (c % K) * (n + 1), n, pat, m, out, &st);
            totalCmp += st.preCompares + st.searchCompares;
        }

        double times[REPS];
        for (int r = 0; r < REPS; r++) {
            SearchStats st;
            double t0 = nowNs();
            for (size_t c = 0; c < calls; c++) {
                sink += SEARCH_ALGORITHMS[a].search(buf + (c % K) * (n + 1), n, pat, m, out, &st);
            }
            times[r] = nowNs() - t0;
        }
        qsort(times, REPS, sizeof(double), cmpDouble);
        double med = (times[REPS / 2 - 1] + times[REPS / 2]) / 2.0;
        printf("%s,%zu,%zu,%zu,%zu,%s,%zu,%.1f,%llu,%.4f\n", textKindKey(kind), n, m, K, K * n,
               SEARCH_ALGORITHMS[a].name, calls, med / (double)calls,
               (unsigned long long)totalCmp, med / (double)totalCmp);
    }
    free(buf);
    free(out);
    free(want);
}

int main(void) {
    size_t engLen = 0;
    char *eng = loadEnglish("data/moby_dick.txt", &engLen);
    if (eng == NULL) {
        fprintf(stderr, "data/moby_dick.txt를 읽지 못했다. 저장소 루트에서 실행하자.\n");
        return 2;
    }
    static const size_t K1000[] = {1, 2, 4, 8, 16, 32, 64, 256, 1000};
    static const size_t K10000[] = {1, 4, 16, 100};
    static const size_t K100000[] = {1, 10};
    const TextKind kinds[] = {TEXT_BINARY, TEXT_DNA, TEXT_ENGLISH};
    const size_t m = 16;

    printf("text,n,m,K,footprint_bytes,algo,calls,ns_per_call,total_compares,ns_per_compare\n");
    for (size_t t = 0; t < 3; t++) {
        for (size_t i = 0; i < sizeof(K1000) / sizeof(K1000[0]); i++) {
            run(kinds[t], 1000, m, K1000[i], eng, engLen);
        }
        for (size_t i = 0; i < sizeof(K10000) / sizeof(K10000[0]); i++) {
            run(kinds[t], 10000, m, K10000[i], eng, engLen);
        }
        for (size_t i = 0; i < sizeof(K100000) / sizeof(K100000[0]); i++) {
            run(kinds[t], 100000, m, K100000[i], eng, engLen);
        }
        run(kinds[t], 1000000, m, 1, eng, engLen); /* 본 실험의 n = 10^6과 같은 조건 */
    }
    free(eng);
    fprintf(stderr, "정확성: %s (불일치 %d건)\n", failures ? "실패" : "모두 일치", failures);
    return failures ? 1 : 0;
}
