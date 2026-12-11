"""실행 출력(텍스트)을 터미널 모양 PNG로 옮긴다. 직접 작성.

    python3 tools/render_capture.py report/screens/01_test.txt report/screens/01_test.png \
        --keep 1-10,40-45 --width 92

- 입력 .txt는 PC에서 명령을 실행해 받은 출력 원문이다 (report/screens/*.txt). 내용은 바꾸지 않는다.
- --keep 으로 보일 줄만 고를 수 있다 (1부터 셈). 건너뛴 줄 자리에는 "… (중략: N줄) …"을 회색으로 적어
  생략했다는 것을 드러낸다.
- 너무 긴 줄은 --width 칸에서 접는다 (접힌 줄은 두 칸 들여 씀).
- 창 테두리나 제목 표시줄은 그리지 않는다. 화면 캡처가 아니라 출력 원문을 옮긴 이미지이기 때문이다.

필요: Pillow, Noto Sans Mono CJK 글꼴 (fonts-noto-cjk).
"""

import argparse
import unicodedata

from PIL import Image, ImageDraw, ImageFont

FONT = "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"
FONT_INDEX = 6  # Noto Sans Mono CJK KR
BG, FG, CMD, DIM = (30, 32, 36), (222, 222, 222), (126, 200, 255), (140, 140, 140)


_font = None
_cw = 1.0


def cell_width(ch):
    """글꼴에서 실제 글자 폭을 재서 몇 칸인지 정한다 (→, … 같은 글자도 맞게)."""
    if _font is not None:
        return max(1, round(_font.getlength(ch) / _cw))
    return 2 if unicodedata.east_asian_width(ch) in ("W", "F") else 1


def wrap(line, width):
    out, cur, w = [], "", 0
    for ch in line:
        cw = cell_width(ch)
        if w + cw > width:
            out.append(cur)
            cur, w = "  ", 2
        cur += ch
        w += cw
    out.append(cur)
    return out


def parse_keep(spec, total):
    keep = set()
    for part in spec.split(","):
        a, _, b = part.partition("-")
        lo, hi = int(a), int(b or a)
        keep.update(range(lo, min(hi, total) + 1))
    return keep


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("dst")
    ap.add_argument("--keep", help="보일 줄 번호 (예: 1-10,40-45). 없으면 전부")
    ap.add_argument("--width", type=int, default=92, help="한 줄 최대 칸 수")
    ap.add_argument("--size", type=int, default=26, help="글자 크기(px)")
    args = ap.parse_args()

    global _font, _cw
    _font = ImageFont.truetype(FONT, args.size, index=FONT_INDEX)
    _cw = _font.getlength("0")
    lines = open(args.src, encoding="utf-8").read().rstrip("\n").split("\n")
    keep = parse_keep(args.keep, len(lines)) if args.keep else set(range(1, len(lines) + 1))

    rows = []  # (text, color)
    skipped = 0
    for i, line in enumerate(lines, 1):
        if i not in keep:
            skipped += 1
            continue
        if skipped:
            rows.append((f"… (중략: {skipped}줄) …", DIM))
            skipped = 0
        color = CMD if line.startswith("$ ") else FG
        for part in wrap(line.expandtabs(4), args.width):
            rows.append((part, color))
    if skipped:
        rows.append((f"… (중략: {skipped}줄) …", DIM))

    font = ImageFont.truetype(FONT, args.size, index=FONT_INDEX)
    cw = font.getlength("0")
    lh = int(args.size * 1.35)
    pad = int(args.size * 0.9)
    W = int(pad * 2 + cw * args.width)
    H = pad * 2 + lh * len(rows)
    img = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(img)
    for k, (text, color) in enumerate(rows):
        x = pad
        for ch in text:  # 한글은 두 칸 폭에 맞춰 찍어 열을 맞춘다
            d.text((x, pad + k * lh), ch, font=font, fill=color)
            x += cw * cell_width(ch)
    img.save(args.dst)
    print(f"{args.dst}: {W}x{H}, {len(rows)}줄")


if __name__ == "__main__":
    main()
