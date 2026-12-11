#!/bin/sh
# report/REPORT.md → report/REPORT.pdf (A4). 직접 작성.
# 필요: pandoc, Google Chrome(또는 Chromium), 한글 글꼴(Noto Sans CJK KR 또는 맑은 고딕)
#   sh tools/pdf/build_pdf.sh
set -e
cd "$(dirname "$0")/../.."
CHROME=${CHROME:-$(command -v google-chrome || command -v chromium || command -v chromium-browser)}
pandoc report/REPORT.md -f gfm -s --metadata title="REPORT" -c ../tools/pdf/report.css -o report/REPORT.html
"$CHROME" --headless --no-sandbox --disable-gpu --allow-file-access-from-files --no-pdf-header-footer \
  --print-to-pdf="$PWD/report/REPORT.pdf" "file://$PWD/report/REPORT.html" 2>/dev/null
rm -f report/REPORT.html
echo "report/REPORT.pdf"
