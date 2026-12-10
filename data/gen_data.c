/* 실험 입력을 파일로 꺼내 본다 — 직접 작성.
 *
 *   make data      →  data/generated/ 아래에 텍스트·패턴 파일을 쓴다
 *
 * 측정(bench/bench.c)은 같은 함수(src/inputs.c)로 입력을 메모리에서 바로
 * 만들므로 이 파일들이 없어도 돈다. 이 프로그램은 "측정에 정확히 무엇이
 * 들어갔는지" 눈으로 확인하고 싶을 때 쓴다. 용량이 커서(약 10MB) 저장소에는
 * 올리지 않고 이 생성 프로그램을 올린다. 씨앗이 고정이라 언제 만들어도 같다.
 *
 * 영어 원문 data/moby_dick.txt는 저장소에 포함되어 있다 (출처는 README).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../src/inputs.h"

static const size_t NS[] = {1000, 10000, 100000, 1000000};
static const size_t MS[] = {4, 16, 64, 256};

static int writeFile(const char *path, const char *buf, size_t len) {
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return 0;
    }
    fwrite(buf, 1, len, f);
    fclose(f);
    return 1;
}

int main(void) {
    size_t englishLen = 0;
    char *english = loadEnglish("data/moby_dick.txt", &englishLen);
    if (english == NULL) {
        fprintf(stderr, "data/moby_dick.txt를 읽지 못했다. 저장소 루트에서 실행하자.\n");
        return 1;
    }
    mkdir("data/generated", 0755);

    char *text = (char *)malloc(1000000);
    char pat[256];
    char path[256];
    int files = 0;

    for (int t = 0; t < TEXT_KIND_COUNT; t++) {
        for (size_t ni = 0; ni < 4; ni++) {
            size_t n = NS[ni];
            makeText(text, n, (TextKind)t, comboSeed((TextKind)t, n, 0, 0), english, englishLen);
            snprintf(path, sizeof(path), "data/generated/%s_n%zu.txt", textKindKey((TextKind)t), n);
            files += writeFile(path, text, n);
            for (size_t mi = 0; mi < 4; mi++) {
                size_t m = MS[mi];
                for (int p = 0; p < PATTERN_KIND_COUNT; p++) {
                    makePattern(pat, m, (TextKind)t, (PatternKind)p, text, n,
                                comboSeed((TextKind)t, n, m, (PatternKind)p));
                    snprintf(path, sizeof(path), "data/generated/%s_n%zu_m%zu_%s.pat",
                             textKindKey((TextKind)t), n, m, p == PATTERN_EXTRACT ? "p0" : "p1");
                    files += writeFile(path, pat, m);
                }
            }
        }
    }
    printf("data/generated/ 에 파일 %d개를 썼다.\n", files);
    free(text);
    free(english);
    return 0;
}
