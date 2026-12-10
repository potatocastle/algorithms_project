/* 유닛 테스트 — 외부 프레임워크 없이 표준 C만 쓴다. (직접 작성)
 * 실행: make test
 *
 * SEARCH_ALGORITHMS 표를 훑으며 모든 방식에 같은 검사를 돌린다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "inputs.h"
#include "search.h"

static int checks = 0;
static int failures = 0;

static void report(const char *algo, const char *name, int ok) {
    checks++;
    if (ok) {
        printf("ok    %-11s %s\n", algo, name);
        return;
    }
    failures++;
    printf("FAIL  %-11s %s\n", algo, name);
}

/* 손으로 답을 적어 둔 경우 */
static void expectPositions(const char *name, const char *text, const char *pat,
                            const size_t *want, size_t wantCount) {
    size_t n = strlen(text), m = strlen(pat);
    size_t out[64];
    for (size_t a = 0; a < SEARCH_ALGORITHM_COUNT; a++) {
        SearchStats st;
        size_t got = SEARCH_ALGORITHMS[a].search(text, n, pat, m, out, &st);
        int ok = got == wantCount && st.matches == wantCount &&
                 (got == 0 || memcmp(out, want, got * sizeof(size_t)) == 0);
        report(SEARCH_ALGORITHMS[a].name, name, ok);
        if (!ok) {
            printf("      got %zu:", got);
            for (size_t i = 0; i < got && i < 64; i++) {
                printf(" %zu", out[i]);
            }
            printf("\n");
        }
    }
}

/* 단순한 기준 구현과 맞춰 본다 (strstr은 NUL을 못 다루므로 여기선 직접 센다). */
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

/* 무작위 입력 여러 개로 세 방식과 기준을 견준다. */
static void fuzz(const char *name, const char *alphabet, size_t sigma, int trials) {
    Rng rng;
    rngSeed(&rng, 12345 + sigma);
    size_t *want = (size_t *)malloc(4096 * sizeof(size_t));
    size_t *got = (size_t *)malloc(4096 * sizeof(size_t));
    char text[4096], pat[64];

    for (size_t a = 0; a < SEARCH_ALGORITHM_COUNT; a++) {
        int ok = 1;
        for (int t = 0; t < trials && ok; t++) {
            size_t n = 1 + rngBelow(&rng, 2000);
            size_t m = 1 + rngBelow(&rng, 40);
            for (size_t i = 0; i < n; i++) {
                text[i] = alphabet[rngBelow(&rng, sigma)];
            }
            if (m <= n && rngBelow(&rng, 2) == 0) {
                memcpy(pat, text + rngBelow(&rng, n - m + 1), m); /* 반드시 출현 */
            } else {
                for (size_t i = 0; i < m; i++) {
                    pat[i] = alphabet[rngBelow(&rng, sigma)];
                }
            }
            SearchStats st;
            size_t w = reference(text, n, pat, m, want);
            size_t g = SEARCH_ALGORITHMS[a].search(text, n, pat, m, got, &st);
            ok = (w == g) && (g == 0 || memcmp(want, got, g * sizeof(size_t)) == 0);
        }
        report(SEARCH_ALGORITHMS[a].name, name, ok);
    }
    free(want);
    free(got);
}

static void testLps(void) {
    /* 중간 제출 5장의 표: P = ABABCABAB → LPS 0 0 1 2 0 1 2 3 4 */
    const char *p = "ABABCABAB";
    size_t want[] = {0, 0, 1, 2, 0, 1, 2, 3, 4};
    size_t lps[9];
    kmpBuildLps(p, 9, lps);
    report("kmp", "LPS 표 (ABABCABAB)", memcmp(lps, want, sizeof(want)) == 0);
}

/* 이론이 정해 주는 비교 횟수 — 측정 카운터가 제대로 세는지 확인한다. */
static void testCounters(void) {
    enum { N = 1000, M = 8 };
    char text[N], pat[M];
    size_t out[N];
    SearchStats st;

    memset(text, 'a', N);
    memset(pat, 'a', M);
    pat[M - 1] = 'b'; /* aᵐ⁻¹b: 단순 비교는 위치마다 정확히 m번 비교 */
    naiveSearch(text, N, pat, M, out, &st);
    report("naive", "최악 입력 비교 = (n-m+1)·m", st.searchCompares == (uint64_t)(N - M + 1) * M);

    kmpSearch(text, N, pat, M, out, &st);
    report("kmp", "검색 비교 <= 2n", st.searchCompares <= 2 * (uint64_t)N);
    report("kmp", "메모리 = m * sizeof(size_t)", st.extraBytes == M * sizeof(size_t));

    /* 무작위 영문자 텍스트, 텍스트에 없는 글자로 된 패턴 → 보이어-무어는 m칸씩 뛴다 */
    for (size_t i = 0; i < N; i++) {
        text[i] = (char)('a' + i % 26);
    }
    memset(pat, 'Z', M);
    boyerMooreSearch(text, N, pat, M, out, &st);
    report("boyerMoore", "없는 글자 패턴: 비교 = floor(n/m)", st.searchCompares == N / M);
    report("naive", "메모리 0", (naiveSearch(text, N, pat, M, out, &st), st.extraBytes == 0));
}

int main(void) {
    /* 중간 제출 3장의 예: T = ABABACABABACA, P = ABAC → [2, 8] */
    size_t ex[] = {2, 8};
    expectPositions("발표 예시 ABAC → [2, 8]", "ABABACABABACA", "ABAC", ex, 2);

    size_t ov[] = {0, 1, 2};
    expectPositions("겹치는 출현 aa in aaaa", "aaaa", "aa", ov, 3);

    size_t whole[] = {0};
    expectPositions("패턴 = 텍스트", "hello", "hello", whole, 1);
    expectPositions("패턴이 텍스트보다 길다", "abc", "abcd", NULL, 0);
    expectPositions("빈 패턴은 0개 (공통 규약)", "abc", "", NULL, 0);
    expectPositions("없는 패턴", "the quick brown fox", "cat", NULL, 0);

    size_t edge[] = {0, 7};
    expectPositions("처음과 끝", "abcXYZ abc", "abc", edge, 2);

    /* 128 이상 바이트 (보이어-무어 표 색인이 음수가 되지 않는지) */
    size_t hi[] = {1};
    expectPositions("높은 바이트 \\xC3\\xA9", "x\xC3\xA9y", "\xC3\xA9", hi, 1);

    testLps();
    testCounters();

    fuzz("무작위 2글자 300회", "01", 2, 300);
    fuzz("무작위 DNA 300회", "ACGT", 4, 300);
    fuzz("무작위 영문 300회", "abcdefghijklmnopqrstuvwxyz", 26, 300);

    printf("\n%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
