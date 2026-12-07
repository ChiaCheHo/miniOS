#!/bin/sh
# 用法：qemu-test.sh <timeout 秒> <預期字串> <qemu 指令與參數...>
#
# 在 QEMU 中執行 miniOS，成功條件：
#   1. QEMU 在時限內結束且 exit code = 0（程式透過 semihosting 回報成功）
#   2. 輸出中包含預期字串
#
# 只用 POSIX sh 語法：macOS 沒有 GNU timeout，所以自己做 watchdog。
set -u

timeout=$1
expect=$2
shift 2

log=$(mktemp "${TMPDIR:-/tmp}/miniOS-test.XXXXXX")
trap 'rm -f "$log"' EXIT

"$@" </dev/null >"$log" 2>&1 &
qemu_pid=$!

( sleep "$timeout" && kill "$qemu_pid" 2>/dev/null && echo "[TIMEOUT after ${timeout}s]" >>"$log" ) \
    >/dev/null 2>&1 &
watchdog_pid=$!

wait "$qemu_pid"
rc=$?
kill "$watchdog_pid" 2>/dev/null
wait "$watchdog_pid" 2>/dev/null

cat "$log"
echo "----"

if [ "$rc" -ne 0 ]; then
    echo "FAILED: QEMU exit code $rc"
    exit 1
fi
if ! grep -qF "$expect" "$log"; then
    echo "FAILED: output does not contain '$expect'"
    exit 1
fi
echo "OK"
