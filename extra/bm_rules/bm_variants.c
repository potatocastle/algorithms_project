/* 보조 실험: 보이어-무어 규칙별 변형. 설명은 bm_variants.h, extra/bm_rules/README.md.
 *
 * ┌─ 출처 ───────────────────────────────────────────────────────────────────┐
 * │ C. Charras & T. Lecroq, "Exact String Matching Algorithms"               │
 * │  · Boyer-Moore 장 (preBmBc, suffixes, preBmGs, BM)                        │
 * │    https://www-igm.univ-mlv.fr/~lecroq/string/node14.html                │
 * │  · Horspool 장 (HORSPOOL)                                                 │
 * │    https://www-igm.univ-mlv.fr/~lecroq/string/node18.html                │
 * │ [원본] 표시가 있는 함수는 이 코드를 가져와 고친 것이다.                     │
 * │ 전처리 세 함수는 src/boyer_moore.c와 같은 원본·같은 수정이다. 본 실험      │
 * │ 코드를 건드리지 않으려고 여기 따로 두었다.                                  │
 * └──────────────────────────────────────────────────────────────────────────┘
 *
 * 원본에서 고친 곳
 *   공통 (src/boyer_moore.c의 [수정] 1–7과 같음): 표를 malloc으로 잡고 크기 기록,
 *     unsigned char 색인, int → ptrdiff_t, suffixes()의 f 초기화, OUTPUT → out 배열,
 *     비교 카운터(COUNT_CMP), 인자 순서 (text, n, pat, m).
 *   [수정] 8 (BM): 이동할 때마다 어느 규칙이 더 멀리 갔는지 RuleStats에 센다.
 *   [수정] 9 (HORSPOOL): 원본은 마지막 글자를 비교한 뒤 memcmp(x, y + j, m - 1)로
 *     나머지를 본다. memcmp 안의 비교는 셀 수 없으므로 왼쪽→오른쪽 루프로 풀어 썼다.
 *     비교 순서와 결과는 memcmp와 같다.
 *
 * 직접 작성한 것
 *   bmBadCharOnly, bmGoodSuffixOnly — BM 함수에서 이동 규칙 하나를 뺀 판.
 *   원본에 없는 함수라 [원본] 표시를 하지 않았다. 비교 루프는 BM과 같다.
 */
#include "bm_variants.h"

#include <stdlib.h>

#define ASIZE 256

/* ---- 전처리 (원본: Charras & Lecroq, src/boyer_moore.c와 동일) ---------- */

/* [원본] preBmBc */
static void preBmBc(const char *x, ptrdiff_t m, ptrdiff_t bmBc[]) {
    for (ptrdiff_t i = 0; i < ASIZE; ++i) {
        bmBc[i] = m;
    }
    for (ptrdiff_t i = 0; i < m - 1; ++i) {
        bmBc[(unsigned char)x[i]] = m - i - 1;
    }
}

/* [원본] suffixes */
static uint64_t suffixes(const char *x, ptrdiff_t m, ptrdiff_t *suff) {
    uint64_t cmp = 0;
    ptrdiff_t f = 0, g;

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
            while (g >= 0) {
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

/* [원본] preBmGs */
static uint64_t preBmGs(const char *x, ptrdiff_t m, ptrdiff_t bmGs[], ptrdiff_t *suff) {
    uint64_t cmp = suffixes(x, m, suff);
    ptrdiff_t j = 0;

    for (ptrdiff_t i = 0; i < m; ++i) {
        bmGs[i] = m;
    }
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

/* 네 변형이 함께 쓰는 준비·정리 (직접 작성) */
typedef struct Tables {
    ptrdiff_t *block, *bmBc, *bmGs, *suff;
} Tables;

/* needBc / needGs: 그 변형이 실제로 쓰는 표만 잡는다 (메모리 측정이 정직하도록) */
static int prepare(Tables *t, const char *x, size_t m, int needBc, int needGs,
                   SearchStats *stats) {
    size_t cells = (needBc ? ASIZE : 0) + (needGs ? 2 * m : 0);
    t->block = (ptrdiff_t *)malloc(cells * sizeof(ptrdiff_t));
    if (t->block == NULL) {
        return 0;
    }
    stats->extraBytes = cells * sizeof(ptrdiff_t);
    ptrdiff_t *p = t->block;
    t->bmBc = needBc ? p : NULL;
    p += needBc ? ASIZE : 0;
    t->bmGs = needGs ? p : NULL;
    t->suff = needGs ? p + m : NULL;
    if (needGs) {
        stats->preCompares = preBmGs(x, (ptrdiff_t)m, t->bmGs, t->suff);
    }
    if (needBc) {
        preBmBc(x, (ptrdiff_t)m, t->bmBc);
    }
    return 1;
}

static void resetRules(RuleStats *r) {
    r->shifts = r->shiftSum = r->bcWins = r->gsWins = r->ties = r->matchShifts = 0;
}

/* 오른쪽→왼쪽 비교 (BM의 비교 루프). 어긋난 위치 i를 돌려준다. -1이면 전부 맞음. */
static inline ptrdiff_t compareRightToLeft(const char *x, const char *y, ptrdiff_t m,
                                           ptrdiff_t j, uint64_t *cmp) {
    ptrdiff_t i = m - 1;
    while (i >= 0) {
        COUNT_CMP(*cmp);
        if (x[i] != y[i + j]) {
            break;
        }
        --i;
    }
    return i;
}

/* ---- 변형 1: 전체 BM + 규칙 집계 ------------------------------------------ */

/* [원본] BM — [수정] 8: 어느 규칙이 이겼는지 센다. 이동 자체는 원본과 같다. */
size_t bmFull(const char *text, size_t n, const char *pat, size_t m,
              size_t *out, SearchStats *stats, RuleStats *rules) {
    Tables t;
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    resetRules(rules);
    if (m == 0 || m > n || !prepare(&t, pat, m, 1, 1, stats)) {
        return 0;
    }
    ptrdiff_t pm = (ptrdiff_t)m, pn = (ptrdiff_t)n, j = 0;
    while (j <= pn - pm) {
        ptrdiff_t i = compareRightToLeft(pat, text, pm, j, &cmp);
        ptrdiff_t shift;
        if (i < 0) {
            out[found++] = (size_t)j;
            shift = t.bmGs[0];
            rules->matchShifts++;
        } else {
            ptrdiff_t gs = t.bmGs[i];
            ptrdiff_t bc = t.bmBc[(unsigned char)text[i + j]] - pm + 1 + i;
            if (gs > bc) {
                rules->gsWins++;
                shift = gs;
            } else if (bc > gs) {
                rules->bcWins++;
                shift = bc;
            } else {
                rules->ties++;
                shift = gs;
            }
        }
        rules->shifts++;
        rules->shiftSum += (uint64_t)shift;
        j += shift;
    }
    free(t.block);
    stats->searchCompares = cmp;
    stats->matches = found;
    return found;
}

/* ---- 변형 2: 나쁜 문자 규칙만 (직접 작성) --------------------------------- */

/* 어긋난 텍스트 글자 c를 패턴 안의 마지막 c에 맞춘다. 그 c가 어긋난 위치보다
 * 오른쪽에 있으면 거리가 0 이하가 되므로 최소 1칸은 민다 (원래 BM 논문의 규칙 그대로).
 * 출현을 찾은 뒤에는 착한 접미사 표가 없으므로, 패턴 끝에 놓인 텍스트 글자로
 * 미는 Horspool식 이동(bmBc[마지막 글자])을 쓴다 — 놓치는 출현 없이 안전하다. */
size_t bmBadCharOnly(const char *text, size_t n, const char *pat, size_t m,
                     size_t *out, SearchStats *stats, RuleStats *rules) {
    Tables t;
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    resetRules(rules);
    if (m == 0 || m > n || !prepare(&t, pat, m, 1, 0, stats)) {
        return 0;
    }
    ptrdiff_t pm = (ptrdiff_t)m, pn = (ptrdiff_t)n, j = 0;
    while (j <= pn - pm) {
        ptrdiff_t i = compareRightToLeft(pat, text, pm, j, &cmp);
        ptrdiff_t shift;
        if (i < 0) {
            out[found++] = (size_t)j;
            shift = t.bmBc[(unsigned char)text[j + pm - 1]];
            rules->matchShifts++;
        } else {
            shift = t.bmBc[(unsigned char)text[i + j]] - pm + 1 + i;
            if (shift < 1) {
                shift = 1;
            }
        }
        rules->shifts++;
        rules->shiftSum += (uint64_t)shift;
        j += shift;
    }
    free(t.block);
    stats->searchCompares = cmp;
    stats->matches = found;
    return found;
}

/* ---- 변형 3: 착한 접미사 규칙만 (직접 작성) ------------------------------- */

/* 착한 접미사 표 bmGs[i]는 항상 1 이상이라 따로 보정할 것이 없다.
 * 아무 글자도 맞지 않은 경우(i = m-1)에는 bmGs[m-1] = 1, 즉 한 칸만 민다. */
size_t bmGoodSuffixOnly(const char *text, size_t n, const char *pat, size_t m,
                        size_t *out, SearchStats *stats, RuleStats *rules) {
    Tables t;
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    resetRules(rules);
    if (m == 0 || m > n || !prepare(&t, pat, m, 0, 1, stats)) {
        return 0;
    }
    ptrdiff_t pm = (ptrdiff_t)m, pn = (ptrdiff_t)n, j = 0;
    while (j <= pn - pm) {
        ptrdiff_t i = compareRightToLeft(pat, text, pm, j, &cmp);
        ptrdiff_t shift;
        if (i < 0) {
            out[found++] = (size_t)j;
            shift = t.bmGs[0];
            rules->matchShifts++;
        } else {
            shift = t.bmGs[i];
        }
        rules->shifts++;
        rules->shiftSum += (uint64_t)shift;
        j += shift;
    }
    free(t.block);
    stats->searchCompares = cmp;
    stats->matches = found;
    return found;
}

/* ---- 변형 4: Horspool -------------------------------------------------- */

/* [원본] HORSPOOL — 패턴 끝에 놓인 텍스트 글자 c 하나만 보고 bmBc[c]만큼 민다.
 * 어디서 어긋났는지와 무관하므로 이동이 항상 1 이상이다. */
size_t horspool(const char *text, size_t n, const char *pat, size_t m,
                size_t *out, SearchStats *stats, RuleStats *rules) {
    Tables t;
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    resetRules(rules);
    if (m == 0 || m > n || !prepare(&t, pat, m, 1, 0, stats)) {
        return 0;
    }
    ptrdiff_t pm = (ptrdiff_t)m, pn = (ptrdiff_t)n, j = 0;
    while (j <= pn - pm) {
        char c = text[j + pm - 1];
        COUNT_CMP(cmp);
        if (pat[pm - 1] == c) {
            /* [수정] 9: memcmp(x, y + j, m - 1)을 세면서 비교하도록 풀어 씀 */
            ptrdiff_t k = 0;
            while (k < pm - 1) {
                COUNT_CMP(cmp);
                if (pat[k] != text[j + k]) {
                    break;
                }
                k++;
            }
            if (k == pm - 1) {
                out[found++] = (size_t)j;
                rules->matchShifts++;
            }
        }
        ptrdiff_t shift = t.bmBc[(unsigned char)c];
        rules->shifts++;
        rules->shiftSum += (uint64_t)shift;
        j += shift;
    }
    free(t.block);
    stats->searchCompares = cmp;
    stats->matches = found;
    return found;
}

const Variant BM_VARIANTS[] = {
    {"bmFull", bmFull},
    {"badCharOnly", bmBadCharOnly},
    {"goodSuffixOnly", bmGoodSuffixOnly},
    {"horspool", horspool},
};

const size_t BM_VARIANT_COUNT = sizeof(BM_VARIANTS) / sizeof(BM_VARIANTS[0]);
