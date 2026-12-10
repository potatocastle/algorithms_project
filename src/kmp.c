/* KMP (Knuth–Morris–Pratt) — 직접 작성.
 *
 * 참고: Cormen et al., "Introduction to Algorithms" 3판 32.4절의 의사코드
 *       (COMPUTE-PREFIX-FUNCTION, KMP-MATCHER). 의사코드의 흐름을 보고 C로 새로
 *       썼으며, 1-기반 인덱스를 0-기반으로 바꾸고 비교 횟수 세기를 넣었다.
 *
 * 패턴으로 실패 함수 LPS를 먼저 만든다. lps[q]는 P[0..q]의 "접두사이면서
 * 접미사인 (자기 자신 제외) 가장 긴 길이"다. 어긋나면 이미 맞춘 부분을 버리지
 * 않고 패턴 쪽만 lps만큼 되돌린다. 텍스트 위치 i는 뒤로 가지 않는다.
 *
 *   전처리   O(m)     (비교 ≤ 2m)
 *   검색     O(n)     (비교 ≤ 2n, 어떤 입력에서도)
 *   추가 메모리 O(m)  (LPS 배열)
 */
#include <stdlib.h>

#include "search.h"

uint64_t kmpBuildLps(const char *pat, size_t m, size_t *lps) {
    uint64_t cmp = 0;
    size_t k = 0; /* 지금까지 맞은 접두사 길이 */

    if (m == 0) {
        return 0;
    }
    lps[0] = 0;
    for (size_t q = 1; q < m; q++) {
        for (;;) {
            COUNT_CMP(cmp);
            if (pat[q] == pat[k]) {
                k++;
                break;
            }
            if (k == 0) {
                break;
            }
            k = lps[k - 1]; /* 더 짧은 경계로 물러난다 */
        }
        lps[q] = k;
    }
    return cmp;
}

size_t kmpSearch(const char *text, size_t n, const char *pat, size_t m,
                 size_t *out, SearchStats *stats) {
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    if (m == 0 || m > n) {
        return 0;
    }

    size_t *lps = (size_t *)malloc(m * sizeof(size_t));
    if (lps == NULL) {
        return 0;
    }
    stats->extraBytes = m * sizeof(size_t);
    stats->preCompares = kmpBuildLps(pat, m, lps);

    size_t q = 0; /* 패턴에서 맞은 글자 수 */
    for (size_t i = 0; i < n; i++) {
        for (;;) {
            COUNT_CMP(cmp);
            if (text[i] == pat[q]) {
                q++;
                break;
            }
            if (q == 0) {
                break;
            }
            q = lps[q - 1];
        }
        if (q == m) {
            out[found++] = i + 1 - m;
            q = lps[m - 1]; /* 겹치는 다음 출현을 위해 경계만큼 남긴다 */
        }
    }

    free(lps);
    stats->searchCompares = cmp;
    stats->matches = found;
    return found;
}
