/* 보조 실험 테스트 — 직접 작성. 실행: make extra-test
 *
 * 1. 네 변형 모두 위치 목록이 정답(memcmp로 센 기준)과 같은가 (무작위 900회 + 손 예시)
 * 2. bmFull이 본 실험의 boyerMooreSearch와 비교 횟수까지 똑같은가
 *    — 집계만 더했지 동작은 바꾸지 않았다는 확인
 * 3. 규칙 집계가 맞아떨어지는가: 이동 횟수 = 이긴 횟수 합 + 동점 + 출현 뒤 이동
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bm_variants.h"
#include "inputs.h"
#include "search.h"

static int checks = 0, failures = 0;

static void report(const char *who, const char *name, int ok) {
    checks++;
    if (!ok) {
        failures++;
    }
    printf("%s  %-15s %s\n", ok ? "ok  " : "FAIL", who, name);
}

static size_t reference(const char *t, size_t n, const char *p, size_t m, size_t *out) {
    size_t c = 0;
    if (m == 0 || m > n) {
        return 0;
    }
    for (size_t i = 0; i + m <= n; i++) {
        if (memcmp(t + i, p, m) == 0) {
            out[c++] = i;
        }
    }
    return c;
}

static void handExamples(void) {
    const char *t = "ABABACABABACA";
    size_t want[] = {2, 8}, out[16];
    for (size_t v = 0; v < BM_VARIANT_COUNT; v++) {
        SearchStats st;
        RuleStats rs;
        size_t g = BM_VARIANTS[v].search(t, strlen(t), "ABAC", 4, out, &st, &rs);
        report(BM_VARIANTS[v].name, "ABAC → [2, 8]", g == 2 && memcmp(out, want, sizeof(want)) == 0);
        g = BM_VARIANTS[v].search("aaaa", 4, "aa", 2, out, &st, &rs);
        report(BM_VARIANTS[v].name, "겹치는 출현 aa in aaaa", g == 3);
    }
}

static void fuzz(const char *name, const char *abc, size_t sigma) {
    Rng rng;
    char text[2048], pat[64];
    size_t *want = malloc(2048 * sizeof(size_t)), *got = malloc(2048 * sizeof(size_t));
    for (size_t v = 0; v < BM_VARIANT_COUNT; v++) {
        rngSeed(&rng, 777 + sigma);
        int ok = 1;
        for (int k = 0; k < 300 && ok; k++) {
            size_t n = 1 + rngBelow(&rng, 2000), m = 1 + rngBelow(&rng, 40);
            for (size_t i = 0; i < n; i++) {
                text[i] = abc[rngBelow(&rng, sigma)];
            }
            if (m <= n && rngBelow(&rng, 2) == 0) {
                memcpy(pat, text + rngBelow(&rng, n - m + 1), m);
            } else {
                for (size_t i = 0; i < m; i++) {
                    pat[i] = abc[rngBelow(&rng, sigma)];
                }
            }
            SearchStats st;
            RuleStats rs;
            size_t w = reference(text, n, pat, m, want);
            size_t g = BM_VARIANTS[v].search(text, n, pat, m, got, &st, &rs);
            ok = w == g && (g == 0 || memcmp(want, got, g * sizeof(size_t)) == 0);
            if (ok && m <= n) {
                ok = rs.shifts == rs.bcWins + rs.gsWins + rs.ties + rs.matchShifts ||
                     BM_VARIANTS[v].search != bmFull;
            }
        }
        report(BM_VARIANTS[v].name, name, ok);
    }
    free(want);
    free(got);
}

/* bmFull = 본 실험의 boyerMooreSearch (비교 횟수·출현·메모리까지) */
static void sameAsMain(void) {
    Rng rng;
    rngSeed(&rng, 4242);
    static char text[100000];
    char pat[300];
    size_t *a = malloc(100001 * sizeof(size_t)), *b = malloc(100001 * sizeof(size_t));
    int ok = 1;
    for (int k = 0; k < 200 && ok; k++) {
        size_t sigma = 2 + rngBelow(&rng, 25);
        size_t n = 1000 + rngBelow(&rng, 99000), m = 1 + rngBelow(&rng, 256);
        for (size_t i = 0; i < n; i++) {
            text[i] = (char)('a' + rngBelow(&rng, sigma));
        }
        memcpy(pat, text + rngBelow(&rng, n - m + 1), m);
        SearchStats s1, s2;
        RuleStats rs;
        size_t g1 = boyerMooreSearch(text, n, pat, m, a, &s1);
        size_t g2 = bmFull(text, n, pat, m, b, &s2, &rs);
        ok = g1 == g2 && s1.preCompares == s2.preCompares &&
             s1.searchCompares == s2.searchCompares && s1.extraBytes == s2.extraBytes &&
             memcmp(a, b, g1 * sizeof(size_t)) == 0;
    }
    report("bmFull", "본 실험 boyerMoore와 비교 횟수까지 동일 (200회)", ok);
    free(a);
    free(b);
}

int main(void) {
    handExamples();
    fuzz("무작위 2글자 300회", "01", 2);
    fuzz("무작위 DNA 300회", "ACGT", 4);
    fuzz("무작위 영문 300회", "abcdefghijklmnopqrstuvwxyz", 26);
    sameAsMain();
    printf("\n%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
