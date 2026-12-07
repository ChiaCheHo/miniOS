# ARMv7-M（Cortex-M3/M4/M7）
CROSS_COMPILE ?= arm-none-eabi-

# Stage 00 先用軟體浮點；Stage 09 才打開 FPU（-mfloat-abi=hard -mfpu=fpv4-sp-d16）
ARCH_CFLAGS := -mcpu=$(CPU) -mthumb -mfloat-abi=soft

ARCH_SRCS := arch/armv7m/vectors.c \
             arch/armv7m/startup.c \
             arch/armv7m/semihost.c
