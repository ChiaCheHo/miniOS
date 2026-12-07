/*
 * 板級介面：kernel/ 只能透過這裡的函式碰觸板子上的周邊。
 * 每個 board/<name>/ 都要實作這些函式。
 */
#ifndef MINIOS_BOARD_H
#define MINIOS_BOARD_H

void board_uart_init(void);
void board_uart_putc(char c);

#endif
