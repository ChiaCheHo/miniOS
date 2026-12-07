/*
 * 最小的主控台輸出（Stage 01 會換成完整的 printf）
 */
#include <stdint.h>
#include "miniOS/board.h"
#include "miniOS/console.h"

void console_putc(char c)
{
    if (c == '\n')
        board_uart_putc('\r');    /* 終端機需要 CR+LF 才會回到行首 */
    board_uart_putc(c);
}

void console_puts(const char *s)
{
    while (*s)
        console_putc(*s++);
}

void console_puthex(uint32_t v)
{
    static const char hex[] = "0123456789abcdef";   /* .rodata，放在 ROM */
    console_puts("0x");
    for (int shift = 28; shift >= 0; shift -= 4)
        console_putc(hex[(v >> shift) & 0xf]);
}
