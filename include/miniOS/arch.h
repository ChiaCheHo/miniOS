/*
 * 架構層介面：kernel/ 只能透過這裡的函式碰觸 CPU 相關功能。
 * 每個 arch/<name>/ 都要實作這些函式。
 */
#ifndef MINIOS_ARCH_H
#define MINIOS_ARCH_H

/* 結束模擬（QEMU semihosting），code = 0 代表成功 */
void arch_exit(int code) __attribute__((noreturn));

/* 停住 CPU，等待中斷 */
void arch_halt(void) __attribute__((noreturn));

#endif
