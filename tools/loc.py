"""구현 난이도 기준 ①: 방식별 코드 줄 수 (주석·빈 줄 제외). 직접 작성.

    make loc      # 또는  python3 tools/loc.py

/* … */ 와 // 주석을 지우고, 공백뿐인 줄을 뺀 줄 수를 센다.
문자열 안의 주석 기호는 이 저장소의 구현 파일에 없으므로 따로 처리하지 않는다.
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILES = {
    "naive": "src/naive.c",
    "kmp": "src/kmp.c",
    "boyerMoore": "src/boyer_moore.c",
}


def code_lines(path):
    text = (ROOT / path).read_text(encoding="utf-8")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return sum(1 for line in text.splitlines() if line.strip())


def count_all():
    return {name: code_lines(path) for name, path in FILES.items()}


if __name__ == "__main__":
    print(f"{'algo':<11} {'file':<20} {'code lines':>10}")
    for name, lines in count_all().items():
        print(f"{name:<11} {FILES[name]:<20} {lines:>10}")
