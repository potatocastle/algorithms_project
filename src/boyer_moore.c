/* 보이어-무어 (Boyer–Moore) — 나쁜 문자 규칙 + 착한 접미사 규칙을 모두 넣은 표준형.
 *
 * ┌─ 출처 ───────────────────────────────────────────────────────────────────┐
 * │ Christian Charras & Thierry Lecroq, "Exact String Matching Algorithms",  │
 * │ Boyer-Moore 장의 C 코드 (preBmBc, suffixes, preBmGs, BM).                 │
 * │ https://www-igm.univ-mlv.fr/~lecroq/string/node14.html                   │
 * │ 아래 [원본] 표시가 있는 함수 넷은 이 코드를 가져와 고친 것이다.             │
 * └──────────────────────────────────────────────────────────────────────────┘
 *
 * 원본에서 고친 곳 (모두 [수정] 주석으로 표시)
 *   1. 표 크기: 원본은 XSIZE·ASIZE 고정 크기 지역 배열이다. 패턴 길이에 맞춰
 *      malloc으로 잡고, 잡은 바이트를 stats->extraBytes에 적는다 (메모리 기준).
 *   2. 글자 색인: 원본은 bmBc[y[i + j]]로 char를 바로 색인한다. char가 부호
 *      있는 환경에서 128 이상 바이트가 음수 색인이 되므로 unsigned char로 바꿨다.
 *   3. 정수 형: int → ptrdiff_t. n이 int 범위를 넘어도 돌게 했다.
 *   4. suffixes()의 f를 0으로 초기화했다 (원본은 미초기화; 첫 사용 전에 반드시
 *      대입되지만 -Wall 경고를 없애려고).
 *   5. 출력: 원본의 OUTPUT(j) 매크로 대신 out 배열에 위치를 적는다.
 *   6. 비교 횟수 세기(COUNT_CMP)를 전처리·검색 루프에 넣었다.
 *      원본의 `for (…; i >= 0 && x[i] == y[i + j]; --i);` 한 줄은 비교를 셀 수
 *      있게 while 루프로 풀어 썼다. 동작은 같다.
 *   7. 공통 인터페이스(SearchFn)에 맞게 인자 순서를 (text, n, pat, m)로 바꿨다.
 *
 *   전처리   O(m + σ)   (σ = 256, 바이트 알파벳)
 *   검색     최선 O(n/m), 최악 O(nm) (출현이 많을 때; Galil 규칙은 넣지 않음)
 *   추가 메모리 O(m + σ)
 */
#include <stdlib.h>

#include "search.h"

#define ASIZE 256 /* 바이트 알파벳 크기 σ */

/* [원본] preBmBc — 나쁜 문자 표.
 * bmBc[c] = 패턴의 마지막 글자를 제외하고 c가 마지막으로 나오는 곳에서 끝까지의 거리.
 * 패턴에 없는 글자는 m (패턴 전체를 넘어간다). */
static void preBmBc(const char *x, ptrdiff_t m, ptrdiff_t bmBc[]) {
    for (ptrdiff_t i = 0; i < ASIZE; ++i) {
        bmBc[i] = m;
    }
    for (ptrdiff_t i = 0; i < m - 1; ++i) {
        bmBc[(unsigned char)x[i]] = m - i - 1; /* [수정] 2: unsigned char 색인 */
    }
}

/* [원본] suffixes — suff[i] = x[0..i]와 x 전체의 가장 긴 공통 접미사 길이. */
static uint64_t suffixes(const char *x, ptrdiff_t m, ptrdiff_t *suff) {
    uint64_t cmp = 0;   /* [수정] 6 */
    ptrdiff_t f = 0, g; /* [수정] 4: f 초기화 */

    suff[m - 1] = m;
    g = m - 1;
    for (ptrdiff_t i = m - 2; i >= 0; --i) {
        if (i > g && suff[i + m - 1 - f] < i - g) {
            suff[i] = suff[i + m - 1 - f];
        } else {
            if (i < g) {
                g = i;
            }
            f = i;
            while (g >= 0) {             /* [수정] 6: 비교를 세려고 조건을 풀어 씀 */
                COUNT_CMP(cmp);
                if (x[g] != x[g + m - 1 - f]) {
                    break;
                }
                --g;
            }
            suff[i] = f - g;
        }
    }
    return cmp;
}

/* [원본] preBmGs — 착한 접미사 표.
 * bmGs[i] = x[i]에서 어긋났을 때(즉 x[i+1..m-1]은 맞았을 때) 밀 거리. */
static uint64_t preBmGs(const char *x, ptrdiff_t m, ptrdiff_t bmGs[], ptrdiff_t *suff) {
    uint64_t cmp = suffixes(x, m, suff); /* [수정] 1: suff를 밖에서 받음 */
    ptrdiff_t j;

    for (ptrdiff_t i = 0; i < m; ++i) {
        bmGs[i] = m;
    }
    j = 0;
    for (ptrdiff_t i = m - 1; i >= 0; --i) {
        if (suff[i] == i + 1) {
            for (; j < m - 1 - i; ++j) {
                if (bmGs[j] == m) {
                    bmGs[j] = m - 1 - i;
                }
            }
        }
    }
    for (ptrdiff_t i = 0; i <= m - 2; ++i) {
        bmGs[m - 1 - suff[i]] = m - 1 - i;
    }
    return cmp;
}

/* [원본] BM — 패턴을 오른쪽 끝부터 왼쪽으로 비교하고, 두 규칙 중 더 멀리
 * 가는 쪽으로 민다. */
size_t boyerMooreSearch(const char *text, size_t n, const char *pat, size_t m,
                        size_t *out, SearchStats *stats) {
    const char *x = pat;  /* 원본 변수 이름을 그대로 쓴다: x = 패턴, y = 텍스트 */
    const char *y = text;
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    if (m == 0 || m > n) {
        return 0;
    }

    /* [수정] 1: 표를 malloc으로. 셋을 한 번에 잡고 크기를 기록한다.
     * suff는 전처리에만 쓰지만 bmGs와 동시에 살아 있으므로 최대 사용량에 넣는다. */
    size_t bytes = (ASIZE + 2 * m) * sizeof(ptrdiff_t);
    ptrdiff_t *block = (ptrdiff_t *)malloc(bytes);
    if (block == NULL) {
        return 0;
    }
    ptrdiff_t *bmBc = block;
    ptrdiff_t *bmGs = block + ASIZE;
    ptrdiff_t *suff = block + ASIZE + m;
    stats->extraBytes = bytes;

    ptrdiff_t pm = (ptrdiff_t)m, pn = (ptrdiff_t)n; /* [수정] 3 */
    stats->preCompares = preBmGs(x, pm, bmGs, suff);
    preBmBc(x, pm, bmBc);

    ptrdiff_t j = 0;
    while (j <= pn - pm) {
        ptrdiff_t i = pm - 1;
        while (i >= 0) {                 /* [수정] 6: 원본의 빈 for 루프를 풀어 씀 */
            COUNT_CMP(cmp);
            if (x[i] != y[i + j]) {
                break;
            }
            --i;
        }
        if (i < 0) {
            out[found++] = (size_t)j;    /* [수정] 5 */
            j += bmGs[0];
        } else {
            ptrdiff_t bc = bmBc[(unsigned char)y[i + j]] - pm + 1 + i; /* [수정] 2 */
            j += (bmGs[i] > bc) ? bmGs[i] : bc;
        }
    }

    free(block);
    stats->searchCompares = cmp;
    stats->matches = found;
    return found;
}
