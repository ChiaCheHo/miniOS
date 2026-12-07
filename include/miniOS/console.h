#ifndef MINIOS_CONSOLE_H
#define MINIOS_CONSOLE_H

#include <stdint.h>

void console_putc(char c);
void console_puts(const char *s);
void console_puthex(uint32_t v);

#endif
