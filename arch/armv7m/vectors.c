/*
 * ARMv7-M 向量表
 *
 * CPU 重置後：
 *   1. 從 vector_table[0] 讀出初始 MSP（主堆疊指標）
 *   2. 從 vector_table[1] 讀出 Reset_Handler 位址，跳過去執行
 * 所以 Cortex-M 不需要任何組語就能進到 C 函式 —— 這是它跟 Cortex-A 很大的不同。
 *
 * 表中函式位址的最低位元必須是 1（Thumb 狀態），編譯器會自動處理。
 */
#include <stdint.h>

extern uint32_t __stack_top;   /* linker.ld 定義 */

void Reset_Handler(void);
void Default_Handler(void);

/* weak alias：之後的 stage 只要定義同名函式就會覆蓋預設值 */
#define WEAK_DEFAULT __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void)        WEAK_DEFAULT;
void HardFault_Handler(void)  WEAK_DEFAULT;
void MemManage_Handler(void)  WEAK_DEFAULT;
void BusFault_Handler(void)   WEAK_DEFAULT;
void UsageFault_Handler(void) WEAK_DEFAULT;
void SVC_Handler(void)        WEAK_DEFAULT;
void DebugMon_Handler(void)   WEAK_DEFAULT;
void PendSV_Handler(void)     WEAK_DEFAULT;
void SysTick_Handler(void)    WEAK_DEFAULT;

typedef void (*vector_t)(void);

__attribute__((section(".vectors"), used))
const vector_t vector_table[16] = {
    (vector_t)&__stack_top,   /*  0: 初始 MSP */
    Reset_Handler,            /*  1: Reset */
    NMI_Handler,              /*  2: NMI */
    HardFault_Handler,        /*  3: HardFault */
    MemManage_Handler,        /*  4: MemManage（MPU 違規，Stage 16） */
    BusFault_Handler,         /*  5: BusFault */
    UsageFault_Handler,       /*  6: UsageFault */
    0, 0, 0, 0,               /*  7-10: 保留 */
    SVC_Handler,              /* 11: SVCall（system call，Stage 03） */
    DebugMon_Handler,         /* 12: Debug Monitor */
    0,                        /* 13: 保留 */
    PendSV_Handler,           /* 14: PendSV（context switch，Stage 07） */
    SysTick_Handler,          /* 15: SysTick（系統計時器，Stage 06） */
    /* 16 之後是外部中斷 IRQ0..，之後的 stage 再加 */
};

/* 未處理的例外：停在這裡，可用 GDB 觀察。Stage 02 會換成會印出暫存器的版本 */
void Default_Handler(void)
{
    for (;;)
        __asm__ volatile("nop");
}
