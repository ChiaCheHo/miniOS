/*
 * Stage 00：開機並驗證 C 執行環境
 *
 * 驗證三件事：
 *   1. .data 的初始值有正確從 ROM 複製到 RAM
 *   2. .bss 有被清零
 *   3. UART 可以輸出
 * 全部通過就印出 [PASS] 並以 exit code 0 結束 QEMU（make test 依此判斷）。
 */
#include <stdint.h>
#include "miniOS/arch.h"
#include "miniOS/board.h"
#include "miniOS/console.h"

static uint32_t data_var = 0xC0FFEE;   /* → .data */
static uint32_t bss_var;               /* → .bss */

extern const void *vector_table;
extern uint32_t __stack_top;

static int check(const char *name, uint32_t got, uint32_t expect)
{
    console_puts("  ");
    console_puts(name);
    console_puts(" = ");
    console_puthex(got);
    if (got == expect) {
        console_puts("  ok\n");
        return 0;
    }
    console_puts("  FAIL, expect ");
    console_puthex(expect);
    console_puts("\n");
    return 1;
}

void kernel_main(void)
{
    int fail = 0;

    board_uart_init();
    console_puts("\nminiOS stage-00: hello from Cortex-M!\n\n");

    console_puts("memory map:\n");
    console_puts("  vector_table @ "); console_puthex((uint32_t)&vector_table); console_puts("\n");
    console_puts("  kernel_main  @ "); console_puthex((uint32_t)&kernel_main);  console_puts("  (bit0=1: Thumb)\n");
    console_puts("  data_var     @ "); console_puthex((uint32_t)&data_var);     console_puts("\n");
    console_puts("  bss_var      @ "); console_puthex((uint32_t)&bss_var);      console_puts("\n");
    console_puts("  stack top    @ "); console_puthex((uint32_t)&__stack_top);  console_puts("\n\n");

    console_puts("C runtime checks:\n");
    fail |= check(".data data_var", data_var, 0xC0FFEE);
    fail |= check(".bss  bss_var ", bss_var, 0);

    console_puts(fail ? "\n[FAIL]\n" : "\n[PASS]\n");
    arch_exit(fail);
}
