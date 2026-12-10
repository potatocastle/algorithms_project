/* 부분 문자열 검색 셋을 하나로 묶는 공통 인터페이스.
 *
 * 문제: 길이 n인 텍스트 T에서 길이 m인 패턴 P가 나타나는 모든 시작 위치를
 *       찾는다. 겹치는 출현도 모두 센다. (중간 제출 3장)
 *
 * 세 구현은 모두 같은 함수 모양(SearchFn)을 갖는다. 측정 코드(bench/bench.c)와
 * 테스트(tests/test_search.c)는 SEARCH_ALGORITHMS 표만 훑으므로, 어떤 알고리즘을
 * 부르는지 이름을 적지 않는다. 그래서 세 방식이 **같은 입력·같은 시계·같은
 * 정확성 검사**를 받는다.
 *
 * (구조는 과제1 샘플 lec-algorithm/hw1-sample-2026의 src/sort.h에 있는
 *  "함수 포인터를 담은 구현 표" 방식을 따랐다. 코드는 새로 작성했다.)
 */
#ifndef SEARCH_H
#define SEARCH_H

#include <stddef.h>
#include <stdint.h>

/* 한 번 검색할 때 모으는 측정값. */
typedef struct SearchStats {
    uint64_t preCompares;    /* 전처리 중 문자 비교 (패턴 글자끼리) */
    uint64_t searchCompares; /* 검색 중 문자 비교 (텍스트 글자 vs 패턴 글자) */
    size_t extraBytes;       /* 전처리 테이블로 malloc한 바이트 (출력 배열 제외) */
    size_t matches;          /* 찾은 출현 수 */
} SearchStats;

/* text[0..n-1]에서 pat[0..m-1]의 모든 시작 위치를 out에 오름차순으로 적고
 * 개수를 돌려준다. out은 부르는 쪽이 최소 (n - m + 1)칸 준비한다.
 * m == 0 이거나 m > n 이면 0을 돌려준다 (세 구현 공통 규약).
 * 텍스트·패턴은 임의의 바이트열이다 (NUL로 끝날 필요 없음). */
typedef size_t (*SearchFn)(const char *text, size_t n, const char *pat, size_t m,
                           size_t *out, SearchStats *stats);

typedef struct SearchAlgorithm {
    const char *name;
    const char *preprocess; /* 전처리 시간 (이론) */
    const char *worstTime;  /* 최악 검색 시간 (이론) */
    const char *extraSpace; /* 추가 메모리 (이론) */
    SearchFn search;
} SearchAlgorithm;

extern const SearchAlgorithm SEARCH_ALGORITHMS[];
extern const size_t SEARCH_ALGORITHM_COUNT;

/* 구현 셋 */
size_t naiveSearch(const char *text, size_t n, const char *pat, size_t m,
                   size_t *out, SearchStats *stats);
size_t kmpSearch(const char *text, size_t n, const char *pat, size_t m,
                 size_t *out, SearchStats *stats);
size_t boyerMooreSearch(const char *text, size_t n, const char *pat, size_t m,
                        size_t *out, SearchStats *stats);

/* KMP의 실패 함수(LPS)만 따로 만든다. 테스트가 중간 제출 5장의 표와 맞춰 본다.
 * lps는 m칸. 돌려주는 값은 전처리 중 문자 비교 횟수. */
uint64_t kmpBuildLps(const char *pat, size_t m, size_t *lps);

void searchStatsReset(SearchStats *s);

/* 비교 횟수 세기.
 *
 * 비교 한 번마다 지역 변수 하나를 1 올린다 (레지스터에 남으므로 매우 싸다).
 * 셋이 똑같이 이 매크로를 쓰므로 시간 측정에 끼는 비용도 같다.
 * `make bench-nocount`는 -DNO_COUNT로 빌드해 이 덧셈을 아예 빼고 시간만 잰다.
 * 두 결과를 견줘 카운터가 시간에 준 영향을 확인한다 (보고서 3.1). */
#ifdef NO_COUNT
#define COUNT_CMP(counter) ((void)0)
#else
#define COUNT_CMP(counter) ((counter)++)
#endif

#endif /* SEARCH_H */
