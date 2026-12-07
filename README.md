# miniOS

從零開始、一步一步打造的 ARM 作業系統 / RTOS 學習專案，參考 [jserv/mini-arm-os](https://github.com/jserv/mini-arm-os)。

- 目標硬體：Cortex-M（RTOS 主線）與 AArch64 Cortex-A（一般 OS 選修）
- 執行環境：QEMU 上游內建機器，之後可移植到實體板
- 支援的開發平台：**macOS** 與 **Ubuntu 22.04**（原生，不需 Docker）
- 每個 stage 都附**架構圖、流程圖**與練習題（`docs/stage-XX.md`，Mermaid 格式，GitHub / VS Code 可直接顯示）

完整規劃：[docs/ROADMAP.md](docs/ROADMAP.md)

## 快速開始

```bash
sh scripts/setup.sh        # 安裝工具（macOS 用 Homebrew，Ubuntu 用 apt）
make test                  # 編譯並在 QEMU 自動測試
make run                   # 在 QEMU 執行（Ctrl-A X 強制離開）
```

除錯（兩個終端機）：

```bash
make debug                 # QEMU 停在第一條指令等待 GDB
make gdb                   # GDB 連線，已在 Reset_Handler / kernel_main 設好中斷點
```

## 目錄結構

```
arch/<arch>/      CPU 相關：向量表、開機、context switch（armv7m、之後 armv8m、aarch64）
board/<board>/    板子相關：linker script、UART 等驅動（mps2-an386 …）
include/miniOS/   kernel 與 arch/board 之間的介面
kernel/           與架構無關的核心
lib/              console、string 等小工具（不使用 libc）
scripts/          setup、QEMU 測試、gdbinit
docs/             路線圖與每個 stage 的筆記
```

## 各階段

| Stage | 主題 | 筆記 |
|---|---|---|
| 00 | Boot：向量表、linker script、.data/.bss、UART、semihosting | [docs/stage-00.md](docs/stage-00.md) |
