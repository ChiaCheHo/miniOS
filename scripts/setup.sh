#!/bin/sh
# 安裝或檢查 miniOS 需要的工具（macOS / Ubuntu 22.04）
#   sh scripts/setup.sh           安裝
#   sh scripts/setup.sh --check   只檢查
set -u

check() {
    ok=0
    for tool in arm-none-eabi-gcc arm-none-eabi-objdump qemu-system-arm; do
        if command -v "$tool" >/dev/null 2>&1; then
            printf '  %-24s %s\n' "$tool" "$(command -v "$tool")"
        else
            printf '  %-24s MISSING\n' "$tool"
            ok=1
        fi
    done
    gdb=$(command -v gdb-multiarch 2>/dev/null || command -v arm-none-eabi-gdb 2>/dev/null)
    if [ -n "$gdb" ]; then
        printf '  %-24s %s\n' "gdb" "$gdb"
    else
        printf '  %-24s MISSING (只有 make gdb 需要)\n' "gdb"
    fi
    return $ok
}

if [ "${1:-}" = "--check" ]; then
    check
    exit $?
fi

case "$(uname -s)" in
Darwin)
    command -v brew >/dev/null 2>&1 || { echo "請先安裝 Homebrew：https://brew.sh"; exit 1; }
    # 用 formula 而非 gcc-arm-embedded cask：不需要 sudo，且 miniOS 不使用 newlib
    brew install qemu arm-none-eabi-gcc arm-none-eabi-binutils arm-none-eabi-gdb
    ;;
Linux)
    if [ -r /etc/os-release ]; then
        . /etc/os-release
        case "${VERSION_ID:-}" in 22.04) ;; *) echo "警告：只在 Ubuntu 22.04 驗證過（目前 ${PRETTY_NAME:-unknown}）";; esac
    fi
    sudo apt-get update
    sudo apt-get install -y make gcc-arm-none-eabi binutils-arm-none-eabi \
                            qemu-system-arm gdb-multiarch
    ;;
*)
    echo "不支援的系統：$(uname -s)"
    exit 1
    ;;
esac

echo
echo "檢查結果："
check
