#!/bin/sh
# 측정 환경을 기록한다 (make bench가 results/env.txt로 저장). 직접 작성.
echo "date: $(date '+%Y-%m-%d %H:%M:%S %z')"
echo "compiler: $(${CC:-gcc} --version | head -n 1)"
echo "flags: -std=c11 -Wall -Wextra -O2"
echo "os: $(uname -srm)"
if [ -r /proc/cpuinfo ]; then
    echo "cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | sed 's/^ //')"
    echo "cores: $(grep -c ^processor /proc/cpuinfo)"
elif command -v sysctl >/dev/null 2>&1; then
    echo "cpu: $(sysctl -n machdep.cpu.brand_string 2>/dev/null)"
fi
