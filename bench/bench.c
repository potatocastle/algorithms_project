/* 측정 — 세 검색 방식을 같은 입력·같은 시계·같은 정확성 검사로 잰다. (직접 작성)
 *
 *   ./bench/bench.out              사람이 읽는 표 (n = 10^6 조합만)
 *   ./bench/bench.out --all        사람이 읽는 표 (모든 조합)
 *   ./bench/bench.out --csv        모든 측정을 CSV로 (make bench가 results/results.csv로 저장)
 *   ./bench/bench.out --csv --reps 3   반복 횟수 바꾸기 (기본 10)
 *
 * 무엇을 재나 (중간 제출 7장)
 *   시간      전처리 + 검색을 합친 한 번의 호출 시간. clock_gettime(CLOCK_MONOTONIC).
 *             REPS(10)번 재서 중앙값. 작은 n은 한 번이 너무 짧아 시계 해상도에 묻히므로
 *             같은 호출을 INNER = max(1, 10^6 / n)번 연달아 돌린 시간을 INNER로 나눈다.
 *             INNER는 n으로만 정해지므로 세 방식이 똑같이 받는다.
 *   비교 횟수 전처리 / 검색을 나눠 센다 (src/search.h의 COUNT_CMP). 환경과 무관하다.
 *   메모리    전처리 테이블로 malloc한 바이트 (출력 배열은 셋이 같으므로 뺀다).
 *   정확성    매 조합마다 세 방식의 위치 목록을, 표준 라이브러리 strstr을 한 칸씩
 *             밀며 반복 호출한 결과(겹침 포함)와 비교한다. 하나라도 다르면 종료 코드 1.
 *
 * 공정하게 재려고 한 것
 *   - 입력은 조합마다 한 번 만들고 세 방식이 같은 버퍼를 읽는다.
 *   - 측정 전에 방식마다 한 번씩 돌려 캐시·분기 예측기를 데운다 (그 결과로 정확성 검사).
 *   - 반복마다 방식의 순서를 돌린다 (rep 0: n,k,b / rep 1: k,b,n / …). 순서 편향 제거.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "inputs.h"
#include "search.h"

#define DEFAULT_REPS 10
#define MAX_REPS 101
#define ENGLISH_PATH "data/moby_dick.txt"

static const size_t NS[] = {1000, 10000, 100000, 1000000};
static const size_t MS[] = {4, 16, 64, 256};
#define N_COUNT (sizeof(NS) / sizeof(NS[0]))
#define M_COUNT (sizeof(MS) / sizeof(MS[0]))
#define MAX_ALGOS 8

typedef struct Row {
    const char *scope;   /* main: 128조합 · allmatch: T=aⁿ, P=aᵐ (보이어-무어의 최악) */
    const char *text;
    const char *pattern;
    size_t n, m;
    const SearchAlgorithm *algo;
    int reps;
    size_t inner;
    double medianNs, minNs, maxNs;
    SearchStats stats;
    int correct;
} Row;

typedef void (*RowSink)(const Row *row);

static volatile size_t sink; /* 컴파일러가 호출을 지우지 못하게 결과를 흘려 둔다 */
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

/* 기준 답: strstr을 한 칸씩 밀며 반복 (겹치는 출현 포함). textZ·patZ는 NUL로 끝난다. */
static size_t oracle(const char *textZ, size_t n, const char *patZ, size_t m, size_t *out) {
    size_t found = 0;
    if (m == 0 || m > n) {
        return 0;
    }
    const char *p = textZ;
    while ((p = strstr(p, patZ)) != NULL) {
        out[found++] = (size_t)(p - textZ);
        p++;
    }
    return found;
}

/* 한 조합 (텍스트·패턴 고정)에서 세 방식을 잰다. */
static void measureCombo(const char *scope, const char *textKey, const char *patKey,
                         const char *textZ, size_t n, const char *patZ, size_t m,
                         int reps, RowSink rowSink) {
    size_t cap = n + 1;
    size_t *want = (size_t *)malloc(cap * sizeof(size_t));
    size_t *got = (size_t *)malloc(cap * sizeof(size_t));
    if (want == NULL || got == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(2);
    }
    size_t wantCount = oracle(textZ, n, patZ, m, want);
    size_t inner = n >= 1000000 ? 1 : 1000000 / n;
    size_t algoCount = SEARCH_ALGORITHM_COUNT;
    Row rows[MAX_ALGOS];
    double times[MAX_ALGOS][MAX_REPS];

    /* 데우기 + 정확성 + 비교 횟수 (비교 횟수는 결정적이라 한 번이면 된다) */
    for (size_t a = 0; a < algoCount; a++) {
        Row *r = &rows[a];
        r->scope = scope;
        r->text = textKey;
        r->pattern = patKey;
        r->n = n;
        r->m = m;
        r->algo = &SEARCH_ALGORITHMS[a];
        r->reps = reps;
        r->inner = inner;
        size_t count = r->algo->search(textZ, n, patZ, m, got, &r->stats);
        r->correct = (count == wantCount) &&
                     (count == 0 || memcmp(got, want, count * sizeof(size_t)) == 0);
        if (!r->correct) {
            failures++;
            fprintf(stderr, "틀림: %s %s/%s n=%zu m=%zu (got %zu, want %zu)\n",
                    r->algo->name, textKey, patKey, n, m, count, wantCount);
        }
    }

    /* 시간: 반복마다 순서를 돌린다 */
    for (int rep = 0; rep < reps; rep++) {
        for (size_t k = 0; k < algoCount; k++) {
            size_t a = (k + (size_t)rep) % algoCount;
            SearchStats st;
            double t0 = nowNs();
            for (size_t it = 0; it < inner; it++) {
                sink += SEARCH_ALGORITHMS[a].search(textZ, n, patZ, m, got, &st);
            }
            double t1 = nowNs();
            times[a][rep] = (t1 - t0) / (double)inner;
        }
    }

    for (size_t a = 0; a < algoCount; a++) {
        qsort(times[a], (size_t)reps, sizeof(double), cmpDouble);
        rows[a].minNs = times[a][0];
        rows[a].maxNs = times[a][reps - 1];
        rows[a].medianNs = (reps % 2) ? times[a][reps / 2]
                                      : (times[a][reps / 2 - 1] + times[a][reps / 2]) / 2.0;
        rowSink(&rows[a]);
    }
    free(want);
    free(got);
}

/* --- 출력 ---------------------------------------------------------------- */

static size_t onlyN = 0; /* 0이면 모든 n */

static void csvHeader(void) {
    printf("scope,text,pattern,n,m,algo,reps,inner,median_ns,min_ns,max_ns,"
           "pre_compares,search_compares,total_compares,compares_per_n,"
           "extra_bytes,matches,correct\n");
}

static void csvRow(const Row *r) {
    uint64_t total = r->stats.preCompares + r->stats.searchCompares;
    printf("%s,%s,%s,%zu,%zu,%s,%d,%zu,%.1f,%.1f,%.1f,%llu,%llu,%llu,%.4f,%zu,%zu,%d\n",
           r->scope, r->text, r->pattern, r->n, r->m, r->algo->name, r->reps, r->inner,
           r->medianNs, r->minNs, r->maxNs,
           (unsigned long long)r->stats.preCompares,
           (unsigned long long)r->stats.searchCompares,
           (unsigned long long)total, (double)total / (double)r->n,
           r->stats.extraBytes, r->stats.matches, r->correct);
}

static void tableRow(const Row *r) {
    static const char *lastText = NULL, *lastKey = NULL;
    static size_t lastM = 0, lastN = 0;
    if (onlyN != 0 && r->n != onlyN) {
        return;
    }
    if (lastText != r->text || lastKey != r->pattern || lastM != r->m || lastN != r->n) {
        printf("\n[%s / %s]  n = %zu, m = %zu\n", r->text, r->pattern, r->n, r->m);
        printf("%-11s %12s %14s %10s %9s %9s %4s\n",
               "algo", "time(us)", "compares", "cmp/n", "extra(B)", "matches", "ok");
        lastText = r->text;
        lastKey = r->pattern;
        lastM = r->m;
        lastN = r->n;
    }
    uint64_t total = r->stats.preCompares + r->stats.searchCompares;
    printf("%-11s %12.2f %14llu %10.3f %9zu %9zu %4s\n", r->algo->name,
           r->medianNs / 1000.0, (unsigned long long)total,
           (double)total / (double)r->n, r->stats.extraBytes, r->stats.matches,
           r->correct ? "yes" : "NO!");
}

/* --- 무엇을 잴 것인가 ------------------------------------------------------ */

static void runAll(int reps, RowSink rowSink) {
    size_t englishLen = 0;
    char *english = loadEnglish(ENGLISH_PATH, &englishLen);
    if (english == NULL) {
        fprintf(stderr, "%s를 읽지 못했다. 저장소 루트에서 실행하자.\n", ENGLISH_PATH);
        exit(2);
    }
    size_t maxN = NS[N_COUNT - 1];
    char *text = (char *)malloc(maxN + 1);
    char *pat = (char *)malloc(MS[M_COUNT - 1] + 1);
    if (text == NULL || pat == NULL) {
        exit(2);
    }

    /* 본 실험: 4 입력 × 4 n × 4 m × 2 패턴 = 128 조합 × 3 방식 */
    for (int t = 0; t < TEXT_KIND_COUNT; t++) {
        for (size_t ni = 0; ni < N_COUNT; ni++) {
            size_t n = NS[ni];
            if (!makeText(text, n, (TextKind)t, comboSeed((TextKind)t, n, 0, 0),
                          english, englishLen)) {
                fprintf(stderr, "텍스트 생성 실패\n");
                exit(2);
            }
            text[n] = '\0';
            for (size_t mi = 0; mi < M_COUNT; mi++) {
                size_t m = MS[mi];
                for (int p = 0; p < PATTERN_KIND_COUNT; p++) {
                    makePattern(pat, m, (TextKind)t, (PatternKind)p, text, n,
                                comboSeed((TextKind)t, n, m, (PatternKind)p));
                    pat[m] = '\0';
                    measureCombo("main", textKindKey((TextKind)t),
                                 patternKindKey((TextKind)t, (PatternKind)p),
                                 text, n, pat, m, reps, rowSink);
                }
            }
        }
    }

    /* 보조 실험: T = aⁿ, P = aᵐ — 모든 위치가 출현이라 보이어-무어가 O(nm)이 된다 */
    for (size_t ni = 0; ni < N_COUNT; ni++) {
        size_t n = NS[ni];
        memset(text, 'a', n);
        text[n] = '\0';
        for (size_t mi = 0; mi < M_COUNT; mi++) {
            size_t m = MS[mi];
            memset(pat, 'a', m);
            pat[m] = '\0';
            measureCombo("allmatch", "worst", "a^m", text, n, pat, m, reps, rowSink);
        }
    }

    free(text);
    free(pat);
    free(english);
}

int main(int argc, char **argv) {
    int csv = 0;
    int all = 0;
    int reps = DEFAULT_REPS;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--csv") == 0) {
            csv = 1;
        } else if (strcmp(argv[i], "--all") == 0) {
            all = 1;
        } else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) {
            reps = atoi(argv[++i]);
            if (reps < 1 || reps > MAX_REPS) {
                fprintf(stderr, "--reps는 1..%d\n", MAX_REPS);
                return 2;
            }
        } else {
            fprintf(stderr, "사용법: %s [--csv] [--all] [--reps N]\n", argv[0]);
            return 2;
        }
    }

    if (csv) {
        csvHeader();
        runAll(reps, csvRow);
    } else {
        onlyN = all ? 0 : NS[N_COUNT - 1];
        printf("=== 부분 문자열 검색 비교: 단순 비교 · KMP · 보이어-무어 ===\n");
        printf("시간 = 전처리 + 검색, %d회 중앙값.  compares = 전처리 + 검색 문자 비교.\n", reps);
        printf("extra = 전처리 테이블 바이트.  ok = strstr 반복 결과와 위치 목록이 같은가.\n");
        if (!all) {
            printf("(n = %zu 조합만 보인다. 전부는 --all, CSV는 --csv)\n", onlyN);
        }
        runAll(reps, tableRow);
    }

    fprintf(stderr, "정확성: %s (불일치 %d건)\n", failures ? "실패" : "모두 일치", failures);
    return failures ? 1 : 0;
}
