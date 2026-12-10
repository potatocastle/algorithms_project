/* 단순 비교 (Brute Force) — 직접 작성.
 *
 * 텍스트의 각 위치 i = 0 … n−m 에 패턴을 대고 왼쪽부터 한 글자씩 비교한다.
 * 어긋나면 패턴을 한 칸만 밀고 처음부터 다시 비교한다.
 *
 *   전처리   없음
 *   최악     O(nm)   (T = aaa…a, P = aa…ab)
 *   평균     ≈ O(n)  (글자 종류가 많은 무작위 텍스트: 대부분 첫 글자에서 어긋남)
 *   추가 메모리 O(1)
 */
#include "search.h"

size_t naiveSearch(const char *text, size_t n, const char *pat, size_t m,
                   size_t *out, SearchStats *stats) {
    uint64_t cmp = 0;
    size_t found = 0;

    searchStatsReset(stats);
    if (m == 0 || m > n) {
        return 0;
    }

    for (size_t i = 0; i + m <= n; i++) {
        size_t j = 0;
        while (j < m) {
            COUNT_CMP(cmp);
            if (text[i + j] != pat[j]) {
                break;
            }
            j++;
        }
        if (j == m) {
            out[found++] = i;
        }
    }

    stats->searchCompares = cmp;
    stats->extraBytes = 0; /* 테이블이 없다 */
    stats->matches = found;
    return found;
}
