# miniOS top-level Makefile
#
# 相容性：必須能在 GNU make 3.81（macOS 內建）上執行，
# 所以不要使用 $(file ...)、.ONESHELL、!= 等新語法。
#
# 用法：
#   make                      # 編譯（預設 BOARD=mps2-an386）
#   make run                  # 在 QEMU 執行
#   make debug  / make gdb    # 兩個終端機：QEMU 等待 GDB 連線 / 啟動 GDB
#   make test                 # 自動測試（CI 使用）
#   make disasm / make size   # 看反組譯 / 各 section 大小
#   make help

BOARD ?= mps2-an386

ifeq ($(wildcard board/$(BOARD)/board.mk),)
$(error 不支援的 BOARD=$(BOARD)，可用：$(notdir $(wildcard board/*)))
endif

include board/$(BOARD)/board.mk   # 提供 ARCH、QEMU、QEMU_MACHINE、LDSCRIPT、BOARD_SRCS
include arch/$(ARCH)/arch.mk      # 提供 CROSS_COMPILE 預設值、ARCH_CFLAGS、ARCH_SRCS

CC      := $(CROSS_COMPILE)gcc
OBJDUMP := $(CROSS_COMPILE)objdump
SIZE    := $(CROSS_COMPILE)size

# GDB：Ubuntu 用 gdb-multiarch；macOS 用 <prefix>gdb
GDB ?= $(shell command -v gdb-multiarch 2>/dev/null || command -v $(CROSS_COMPILE)gdb 2>/dev/null)

BUILD := build/$(BOARD)
ELF   := $(BUILD)/miniOS.elf

SRCS := $(ARCH_SRCS) $(BOARD_SRCS) $(wildcard kernel/*.c) $(wildcard lib/*.c)
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

CFLAGS := $(ARCH_CFLAGS) -std=c11 -ffreestanding -fno-common \
          -Og -g3 -Wall -Wextra -Werror=implicit-function-declaration \
          -Iinclude -Iboard/$(BOARD)
LDFLAGS := $(ARCH_CFLAGS) -nostdlib -nostartfiles -T $(LDSCRIPT) \
           -Wl,-Map=$(BUILD)/miniOS.map -Wl,--gc-sections

QEMU_ARGS := -M $(QEMU_MACHINE) -kernel $(ELF) \
             -semihosting-config enable=on,target=native

TEST_TIMEOUT ?= 10
TEST_EXPECT  ?= [PASS]

.PHONY: all run debug gdb test disasm size clean check-tools help

all: $(ELF)

$(ELF): $(OBJS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	@$(SIZE) $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

run: $(ELF)
	@echo "== QEMU $(QEMU_MACHINE)（結束：程式自行退出，或按 Ctrl-A 再按 X）=="
	$(QEMU) $(QEMU_ARGS) -nographic

debug: $(ELF)
	@echo "== QEMU 停在第一條指令，等待 GDB 連到 localhost:1234（另開終端機執行 make gdb）=="
	$(QEMU) $(QEMU_ARGS) -nographic -s -S

gdb: $(ELF)
	@test -n "$(GDB)" || { echo "找不到 GDB，請執行 scripts/setup.sh"; exit 1; }
	$(GDB) -q -x scripts/gdbinit $(ELF)

test: $(ELF)
	@sh scripts/qemu-test.sh $(TEST_TIMEOUT) "$(TEST_EXPECT)" \
	    $(QEMU) $(QEMU_ARGS) -display none -serial stdio -monitor none

disasm: $(ELF)
	$(OBJDUMP) -d -S $(ELF) | less

size: $(ELF)
	$(SIZE) -A -x $(ELF)

check-tools:
	@sh scripts/setup.sh --check

clean:
	rm -rf build

help:
	@echo "make [BOARD=$(BOARD)] [all|run|debug|gdb|test|disasm|size|check-tools|clean]"
	@echo "可用的 BOARD：$(notdir $(wildcard board/*))"

-include $(DEPS)
