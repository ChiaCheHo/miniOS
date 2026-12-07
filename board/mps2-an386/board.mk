# ARM MPS2 + AN386 FPGA image：Cortex-M4F
# QEMU 文件：https://www.qemu.org/docs/master/system/arm/mps2.html
ARCH         := armv7m
CPU          := cortex-m4
QEMU         ?= qemu-system-arm
QEMU_MACHINE := mps2-an386
LDSCRIPT     := board/$(BOARD)/linker.ld
BOARD_SRCS   := board/$(BOARD)/uart.c
