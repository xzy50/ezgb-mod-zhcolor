#!/bin/sh
# 一键编译 EZ-Flash Junior 中文彩色定制内核 (xzy50/ezgb-mod-zhcolor -> ezgb.dat)
# 用法:
#   ./build.sh           编译中文彩色版 (release/zh/ezgb.dat, 512 KB / 32 Banks)
#   ./build.sh --en      编译英文对照版 (release/en/ezgb.dat, 256 KB / 16 Banks)
#   ./build.sh --both    同时编译中英文两版
#   ./build.sh --clean   清理中间编译产物
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE"

if [ -z "${GBDK:-}" ]; then
    if [ -x "$HERE/tools/gbdk-2020-4.5.0/gbdk/bin/lcc" ]; then
        GBDK="$HERE/tools/gbdk-2020-4.5.0/gbdk"
    elif [ -x "/home/spark/tools/gbdk/bin/lcc" ]; then
        GBDK="/home/spark/tools/gbdk"
    elif command -v lcc >/dev/null 2>&1; then
        LCC_BIN=$(command -v lcc)
        GBDK=$(cd "$(dirname "$LCC_BIN")/.." && pwd)
    else
        echo "[ERROR] 未找到 GBDK-2020 (lcc)。请设置环境变量 GBDK=/path/to/gbdk 或将其放入 tools/gbdk-2020-4.5.0/gbdk" >&2
        exit 1
    fi
fi

MODE="${1:---zh}"
case "$MODE" in
    --clean|clean)
        make GBDK="$GBDK" LANG=zh clean
        make GBDK="$GBDK" LANG=en clean
        echo "[OK] 已清理编译中间文件"
        exit 0
        ;;
    --distclean|distclean)
        make GBDK="$GBDK" LANG=zh distclean
        make GBDK="$GBDK" LANG=en distclean
        echo "[OK] 已清理编译中间文件与 release 输出"
        exit 0
        ;;
    --en|en)
        make GBDK="$GBDK" LANG=en clean
        make GBDK="$GBDK" LANG=en all
        ;;
    --both|both)
        make GBDK="$GBDK" LANG=en clean
        make GBDK="$GBDK" LANG=en all
        make GBDK="$GBDK" LANG=zh clean
        make GBDK="$GBDK" LANG=zh all
        ;;
    --zh|zh|*)
        make GBDK="$GBDK" LANG=zh clean
        make GBDK="$GBDK" LANG=zh all
        ;;
esac

echo ""
echo "=== 构建完成 ==="
for f in release/zh/ezgb.dat release/en/ezgb.dat; do
    if [ -f "$f" ]; then
        sz=$(wc -c < "$f" | tr -d ' ')
        if command -v sha256sum >/dev/null 2>&1; then
            h=$(sha256sum "$f" | awk '{print $1}')
        else
            h=$(shasum -a 256 "$f" | awk '{print $1}')
        fi
        echo "  $f  (${sz} bytes)  SHA-256: $h"
    fi
done
