/*
 * ARM semihosting：讓目標程式透過除錯器（這裡是 QEMU）呼叫主機的服務。
 *
 * 在 ARMv7-M 上，semihosting 呼叫是執行 `bkpt 0xab`，r0 = 操作碼、r1 = 參數。
 * 我們只用 SYS_EXIT 讓 QEMU 結束並回傳 exit code，好讓 `make test` / CI 判斷成敗。
 *
 * 注意：在沒接除錯器的實體板上執行 bkpt 會觸發 HardFault，
 * 所以 arch_exit() 只適合在 QEMU / 除錯環境使用。
 */
#include <stdint.h>
#include "miniOS/arch.h"

#define SYS_EXIT                       0x18
#define ADP_Stopped_ApplicationExit    0x20026   /* → QEMU exit code 0 */
#define ADP_Stopped_RunTimeErrorUnknown 0x20023  /* → QEMU exit code 1 */

static inline uint32_t semihost_call(uint32_t op, uint32_t arg)
{
    register uint32_t r0 __asm__("r0") = op;
    register uint32_t r1 __asm__("r1") = arg;
    __asm__ volatile("bkpt 0xab" : "+r"(r0) : "r"(r1) : "memory");
    return r0;
}

void arch_exit(int code)
{
    semihost_call(SYS_EXIT, code == 0 ? ADP_Stopped_ApplicationExit
                                      : ADP_Stopped_RunTimeErrorUnknown);
    arch_halt();
}

void arch_halt(void)
{
    for (;;)
        __asm__ volatile("wfi");
}
