/*
 * ARM CMSDK APB UART 驅動（輪詢版）
 * 規格：ARM Cortex-M System Design Kit Technical Reference Manual, "APB UART"
 */
#include <stdint.h>
#include "miniOS/board.h"

#define UART0_BASE 0x40004000u

/* 用 struct 對應暫存器排列；volatile 告訴編譯器每次都要真的讀寫硬體 */
struct cmsdk_uart {
    volatile uint32_t data;        /* 0x00 讀：RX 資料 / 寫：TX 資料 */
    volatile uint32_t state;       /* 0x04 bit0 = TX buffer full */
    volatile uint32_t ctrl;        /* 0x08 bit0 = TX enable, bit1 = RX enable */
    volatile uint32_t intstatus;   /* 0x0C */
    volatile uint32_t bauddiv;     /* 0x10 鮑率除數，最小 16 */
};

#define UART0      ((struct cmsdk_uart *)UART0_BASE)
#define STATE_TXFULL (1u << 0)
#define CTRL_TXEN    (1u << 0)

void board_uart_init(void)
{
    UART0->bauddiv = 16;          /* QEMU 不在意鮑率，但規格要求 >= 16 */
    UART0->ctrl    = CTRL_TXEN;   /* 沒開 TX，QEMU 會丟掉寫入的字元 */
}

void board_uart_putc(char c)
{
    while (UART0->state & STATE_TXFULL)
        ;                         /* 輪詢（busy-wait）直到可以送 */
    UART0->data = (uint32_t)(unsigned char)c;
}
