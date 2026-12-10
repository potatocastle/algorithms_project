/* 실험 입력 만들기 — 직접 작성. 설명은 inputs.h. */
#include "inputs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE_SEED 20261018u /* 중간 제출일. 모든 씨앗이 여기서 갈라진다. */

/* xorshift64* (Vigna, 2014). 상수는 논문의 값. 구현은 직접 썼다. */
void rngSeed(Rng *r, uint64_t seed) {
    r->state = seed ? seed : 0x9E3779B97F4A7C15ull; /* 0이면 영원히 0이 된다 */
}

uint64_t rngNext(Rng *r) {
    uint64_t x = r->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    r->state = x;
    return x * 0x2545F4914F6CDD1Dull;
}

size_t rngBelow(Rng *r, size_t bound) {
    /* 상위 비트를 쓴다 (하위 비트보다 품질이 좋다). bound가 작아 치우침은 무시할 만하다. */
    return (size_t)((rngNext(r) >> 11) % bound);
}

const char *textKindKey(TextKind kind) {
    switch (kind) {
        case TEXT_BINARY:  return "binary";
        case TEXT_DNA:     return "dna";
        case TEXT_ENGLISH: return "english";
        case TEXT_WORST:   return "worst";
        default:           return "unknown";
    }
}

const char *patternKindKey(TextKind text, PatternKind kind) {
    if (text == TEXT_WORST) {
        return kind == PATTERN_EXTRACT ? "a^(m-1)b" : "ba^(m-1)";
    }
    return kind == PATTERN_EXTRACT ? "extract" : "random";
}

char *loadEnglish(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0) {
        fclose(f);
        return NULL;
    }
    char *buf = (char *)malloc((size_t)size + 1);
    if (buf == NULL) {
        fclose(f);
        return NULL;
    }
    size_t got = fread(buf, 1, (size_t)size, f);
    fclose(f);
    buf[got] = '\0';
    *len = got;
    return buf;
}

static const char *alphabetOf(TextKind kind, size_t *sigma) {
    switch (kind) {
        case TEXT_BINARY:
            *sigma = 2;
            return "01";
        case TEXT_DNA:
            *sigma = 4;
            return "ACGT";
        default:
            /* 영어의 무작위 패턴은 소문자 26자에서 뽑는다 */
            *sigma = 26;
            return "abcdefghijklmnopqrstuvwxyz";
    }
}

int makeText(char *text, size_t n, TextKind kind, uint64_t seed,
             const char *english, size_t englishLen) {
    Rng rng;
    rngSeed(&rng, seed);

    switch (kind) {
        case TEXT_BINARY:
        case TEXT_DNA: {
            size_t sigma;
            const char *abc = alphabetOf(kind, &sigma);
            for (size_t i = 0; i < n; i++) {
                text[i] = abc[rngBelow(&rng, sigma)];
            }
            return 1;
        }
        case TEXT_ENGLISH:
            if (english == NULL || englishLen < n) {
                return 0;
            }
            memcpy(text, english, n); /* 원문 앞에서부터 n바이트 */
            return 1;
        case TEXT_WORST:
            memset(text, 'a', n);
            return 1;
        default:
            return 0;
    }
}

void makePattern(char *pat, size_t m, TextKind textKind, PatternKind kind,
                 const char *text, size_t n, uint64_t seed) {
    Rng rng;
    rngSeed(&rng, seed ^ 0xA5A5A5A5u);

    if (textKind == TEXT_WORST) {
        memset(pat, 'a', m);
        if (kind == PATTERN_EXTRACT) {
            pat[m - 1] = 'b'; /* aᵐ⁻¹b */
        } else {
            pat[0] = 'b';     /* baᵐ⁻¹ */
        }
        return;
    }
    if (kind == PATTERN_EXTRACT) {
        size_t start = rngBelow(&rng, n - m + 1);
        memcpy(pat, text + start, m);
        return;
    }
    size_t sigma;
    const char *abc = alphabetOf(textKind, &sigma);
    for (size_t i = 0; i < m; i++) {
        pat[i] = abc[rngBelow(&rng, sigma)];
    }
}

uint64_t comboSeed(TextKind t, size_t n, size_t m, PatternKind p) {
    /* 텍스트 씨앗은 (종류, n)에만 의존해야 같은 n의 텍스트가 m과 무관하게 같다.
     * 그래서 이 함수는 패턴 씨앗에만 쓰고, 텍스트 씨앗은 comboSeed(t, n, 0, 0). */
    uint64_t s = BASE_SEED;
    s = s * 1000003u + (uint64_t)t;
    s = s * 1000003u + (uint64_t)n;
    s = s * 1000003u + (uint64_t)m;
    s = s * 1000003u + (uint64_t)p;
    return s;
}
