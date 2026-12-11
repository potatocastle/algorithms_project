/* 측정 방식 검증 실험 (보충) — 직접 작성.
 * 영어 n = 10^6에서만 비교 한 번당 시간이 2배로 뛴 원인이 "패턴 첫 글자의 빈도"인지 확인한다.
 * 같은 텍스트(Moby Dick 앞 10^6바이트)에, 본 실험의 n = 10^6 패턴과 n = 10^5 패턴을 바꿔 넣어 잰다.
 * 텍스트·메모리·호출 횟수가 같으므로, 차이는 패턴에서만 온다. */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inputs.h"
#include "search.h"

static double nowNs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e9 + t.tv_nsec; }
static int cmpD(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static volatile size_t sink;

int main(void) {
    size_t L, n = 1000000, m = 16;
    char *eng = loadEnglish("data/moby_dick.txt", &L);
    if (!eng) { fprintf(stderr, "data/moby_dick.txt 없음\n"); return 2; }
    size_t *out = malloc((n + 1) * sizeof(size_t));
    size_t srcN[] = {1000000, 100000};
    printf("pattern_from_n,pattern,first_char_freq,algo,ms,compares_per_n,ns_per_compare\n");
    for (int pi = 0; pi < 2; pi++) {
        char p[17];
        makePattern(p, m, TEXT_ENGLISH, PATTERN_EXTRACT, eng, srcN[pi], comboSeed(TEXT_ENGLISH, srcN[pi], m, PATTERN_EXTRACT));
        p[m] = 0;
        size_t f = 0;
        for (size_t k = 0; k < n; k++) f += eng[k] == p[0];
        for (size_t a = 0; a < SEARCH_ALGORITHM_COUNT; a++) {
            SearchStats st; double t[10];
            SEARCH_ALGORITHMS[a].search(eng, n, p, m, out, &st);
            for (int r = 0; r < 10; r++) { double t0 = nowNs(); sink += SEARCH_ALGORITHMS[a].search(eng, n, p, m, out, &st); t[r] = nowNs() - t0; }
            qsort(t, 10, sizeof(double), cmpD);
            double med = (t[4] + t[5]) / 2; unsigned long long c = st.preCompares + st.searchCompares;
            for (char *q = p; *q; q++) if (*q == '\n') *q = ' ';
            printf("%zu,\"%s\",%.3f,%s,%.3f,%.4f,%.2f\n", srcN[pi], p, (double)f / n, SEARCH_ALGORITHMS[a].name, med / 1e6, (double)c / n, med / c);
        }
    }
    return 0;
}
