/*
 * mps2-an386 linker script
 *
 * QEMU 的 mps2-an386 記憶體配置（節錄）：
 *   0x00000000  ZBT SSRAM1  4 MB  → 當作 "ROM" 放程式碼與向量表
 *   0x20000000  ZBT SSRAM2/3 4 MB → 當作 RAM 放 .data / .bss / stack
 *   0x40004000  CMSDK UART0
 *
 * 在真實 MCU 上，ROM 是 Flash（唯讀），所以 .data 的初始值必須存在 Flash，
 * 開機時再由 Reset_Handler 複製到 RAM —— 這就是 LMA（載入位址）與 VMA（執行位址）的差別。
 * 這裡刻意照真實 MCU 的方式安排，方便之後移植到實體板。
 */

MEMORY
{
    ROM (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

ENTRY(Reset_Handler)

STACK_SIZE = 4K;

SECTIONS
{
    /* 向量表必須在 0x00000000（VTOR 重置值），CPU 開機時從這裡讀 SP 與 PC */
    .text :
    {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > ROM

    /* .data：VMA 在 RAM，LMA（AT>）在 ROM */
    .data :
    {
        . = ALIGN(4);
        __data_start = .;
        *(.data*)
        . = ALIGN(4);
        __data_end = .;
    } > RAM AT> ROM
    __data_load = LOADADDR(.data);

    /* .bss：只記錄範圍，開機時清零，不占 ROM 空間 */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM

    /* 開機用的 main stack（MSP），AAPCS 要求 8-byte 對齊 */
    .stack (NOLOAD) :
    {
        . = ALIGN(8);
        __stack_bottom = .;
        . = . + STACK_SIZE;
        . = ALIGN(8);
        __stack_top = .;
    } > RAM

    /DISCARD/ : { *(.ARM.exidx*) *(.comment) }
}
