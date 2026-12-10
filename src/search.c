/* 구현 표. 새 검색 방식을 넣으려면 여기 한 줄만 더하면 된다.
 * 측정·테스트는 이 표를 훑으므로 고칠 필요가 없다. (직접 작성) */
#include "search.h"

const SearchAlgorithm SEARCH_ALGORITHMS[] = {
    {"naive",      "-",        "O(nm)", "O(1)",         naiveSearch},
    {"kmp",        "O(m)",     "O(n)",  "O(m)",         kmpSearch},
    {"boyerMoore", "O(m+s)",   "O(nm)", "O(m+s)",       boyerMooreSearch},
};

const size_t SEARCH_ALGORITHM_COUNT = sizeof(SEARCH_ALGORITHMS) / sizeof(SEARCH_ALGORITHMS[0]);

void searchStatsReset(SearchStats *s) {
    s->preCompares = 0;
    s->searchCompares = 0;
    s->extraBytes = 0;
    s->matches = 0;
}
