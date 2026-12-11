/* 실험 입력 만들기 — 직접 작성.
 *
 * 같은 (종류, n, m, 패턴 방식, 씨앗)이면 어느 컴퓨터에서든 바이트 하나까지
 * 같은 텍스트·패턴이 나와야 숫자를 다시 얻을 수 있다. 그래서 C 표준 rand()를
 * 쓰지 않는다 (rand의 수열은 libc마다 다르다). 대신 아래 xorshift64* 를 직접
 * 구현해 쓴다 — 몇 줄짜리라 어디서나 같은 수열을 낸다.
 */
#ifndef INPUTS_H
#define INPUTS_H

#include <stddef.h>
#include <stdint.h>

/* 텍스트 종류 (중간 제출 8장) */
typedef enum TextKind {
    TEXT_BINARY,  /* {0,1} 균등 무작위 — 작은 알파벳 (σ = 2) */
    TEXT_DNA,     /* {A,C,G,T} 균등 무작위 (σ = 4) */
    TEXT_ENGLISH, /* 영어 원문: Moby Dick (NLTK의 Project Gutenberg 말뭉치판, 저작권 만료) 앞부분 */
    TEXT_WORST,   /* T = aⁿ */
    TEXT_KIND_COUNT
} TextKind;

/* 패턴 뽑는 방식
 *   무작위 텍스트·영어:  EXTRACT = 텍스트에서 잘라냄(반드시 출현)
 *                         RANDOM  = 알파벳에서 무작위 생성(긴 패턴은 거의 미출현)
 *   최악 입력(aⁿ):       EXTRACT 자리 → P = aᵐ⁻¹b  ("꼬리에서 어긋남": 단순 비교의 최악)
 *                         RANDOM  자리 → P = baᵐ⁻¹  ("머리에서 어긋남": 그 반대형)
 */
typedef enum PatternKind {
    PATTERN_EXTRACT,
    PATTERN_RANDOM,
    PATTERN_KIND_COUNT
} PatternKind;

typedef struct Rng {
    uint64_t state;
} Rng;

void rngSeed(Rng *r, uint64_t seed);
uint64_t rngNext(Rng *r);
size_t rngBelow(Rng *r, size_t bound); /* [0, bound) */

const char *textKindKey(TextKind kind);       /* CSV용 ASCII 이름 */
const char *patternKindKey(TextKind text, PatternKind kind);

/* 영어 원문을 통째로 읽는다. 실패하면 NULL. 길이는 *len에. 돌려받은 버퍼는 free. */
char *loadEnglish(const char *path, size_t *len);

/* text[0..n-1]을 채운다. english는 TEXT_ENGLISH일 때만 쓴다 (길이 >= n이어야 함). */
int makeText(char *text, size_t n, TextKind kind, uint64_t seed,
             const char *english, size_t englishLen);

/* pat[0..m-1]을 채운다. 텍스트를 먼저 만든 뒤 부른다. */
void makePattern(char *pat, size_t m, TextKind textKind, PatternKind kind,
                 const char *text, size_t n, uint64_t seed);

/* 조합마다 다른 씨앗을 결정적으로 만든다. */
uint64_t comboSeed(TextKind t, size_t n, size_t m, PatternKind p);

#endif /* INPUTS_H */
