/*
 * Reset_Handler：C 語言執行環境的建立
 *
 * 進到這裡時，硬體已經幫我們設好 MSP，但 C 語言還「不完整」：
 *   - 有初始值的全域變數（.data）在 RAM 中還是垃圾 → 從 ROM 複製
 *   - 未初始化的全域變數（.bss）C 標準規定要是 0 → 清零
 * 做完這兩件事，才能呼叫一般的 C 程式（kernel_main）。
 *
 * 注意：此函式執行時 .data/.bss 尚未就緒，所以這裡「不能」使用任何全域變數。
 */
#include <stdint.h>
#include "miniOS/arch.h"

extern uint32_t __data_load, __data_start, __data_end;   /* linker.ld 定義 */
extern uint32_t __bss_start, __bss_end;

void kernel_main(void);

void Reset_Handler(void)
{
    /* 1. 複製 .data：ROM(LMA) → RAM(VMA) */
    uint32_t *src = &__data_load;
    uint32_t *dst = &__data_start;
    while (dst < &__data_end)
        *dst++ = *src++;

    /* 2. 清零 .bss */
    for (dst = &__bss_start; dst < &__bss_end; )
        *dst++ = 0;

    /* 3. 進入 kernel */
    kernel_main();

    /* kernel_main 不應返回；萬一返回就以失敗結束 */
    arch_exit(1);
}
