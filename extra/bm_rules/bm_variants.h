/* 보조 실험: 보이어-무어의 두 이동 규칙을 따로 보기 위한 변형들.
 *
 * 본 실험(src/)과 분리된 코드다. 본 실험의 세 방식은 그대로 두고, 여기서만
 * 보이어-무어를 규칙별로 쪼개서 잰다. 설명은 extra/bm_rules/README.md.
 *
 *   bmFull        두 규칙 중 더 먼 쪽 (src/boyer_moore.c와 같은 동작) + 어느 규칙이 이겼는지 집계
 *   bmBadCharOnly 나쁜 문자 규칙만 (보이어-무어의 오른쪽→왼쪽 비교 루프는 그대로)
 *   bmGoodSuffix  착한 접미사 규칙만 (비교 루프는 그대로)
 *   horspool      Horspool 알고리즘 — 나쁜 문자 규칙을 단순화한 널리 쓰이는 변형
 */
#ifndef BM_VARIANTS_H
#define BM_VARIANTS_H

#include <stddef.h>
#include <stdint.h>

#include "search.h" /* SearchStats, COUNT_CMP — 본 실험과 같은 잣대로 센다 */

/* 이동(shift)에 대한 집계 */
typedef struct RuleStats {
    uint64_t shifts;      /* 패턴을 민 횟수 */
    uint64_t shiftSum;    /* 민 칸 수의 합 → 평균 이동 = shiftSum / shifts */
    uint64_t bcWins;      /* (bmFull) 나쁜 문자 규칙이 더 멀리 간 횟수 */
    uint64_t gsWins;      /* (bmFull) 착한 접미사 규칙이 더 멀리 간 횟수 */
    uint64_t ties;        /* (bmFull) 두 규칙이 같은 거리 */
    uint64_t matchShifts; /* 출현을 찾은 뒤의 이동 (어긋남이 없어 규칙 경쟁이 아님) */
} RuleStats;

typedef size_t (*VariantFn)(const char *text, size_t n, const char *pat, size_t m,
                            size_t *out, SearchStats *stats, RuleStats *rules);

typedef struct Variant {
    const char *name;
    VariantFn search;
} Variant;

extern const Variant BM_VARIANTS[];
extern const size_t BM_VARIANT_COUNT;

size_t bmFull(const char *text, size_t n, const char *pat, size_t m,
              size_t *out, SearchStats *stats, RuleStats *rules);
size_t bmBadCharOnly(const char *text, size_t n, const char *pat, size_t m,
                     size_t *out, SearchStats *stats, RuleStats *rules);
size_t bmGoodSuffixOnly(const char *text, size_t n, const char *pat, size_t m,
                        size_t *out, SearchStats *stats, RuleStats *rules);
size_t horspool(const char *text, size_t n, const char *pat, size_t m,
                size_t *out, SearchStats *stats, RuleStats *rules);

#endif /* BM_VARIANTS_H */
