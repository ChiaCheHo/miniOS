# miniOS 學習路線圖

> 參考：[jserv/mini-arm-os](https://github.com/jserv/mini-arm-os)
> 目標：用「一步一個可執行的小 OS」的方式，複習作業系統原理並一路走到 RTOS，
> 且能在**現行主流 ARM**（Cortex-M 微控制器與 64 位元 Cortex-A）上執行。

---

## 1. 和 mini-arm-os 的差異與定位

| 項目 | mini-arm-os | miniOS（本專案） |
|---|---|---|
| 目標硬體 | STM32F429（Cortex-M4），依賴舊的 qemu_stm32 分支 | 上游 QEMU 內建機器 + 真實開發板，兩條架構線 |
| 架構 | 只有 ARMv7-M | ARMv7-M / ARMv8-M（Cortex-M）＋ ARMv8-A AArch64（Cortex-A） |
| 結構 | 每一步是獨立資料夾、程式碼複製 | 單一程式碼庫，`arch/` + `board/` 抽象層，每一步用 git tag 標記 |
| 終點 | 簡單 preemptive threads | 完整小型 RTOS（優先權排程、同步原語、tickless、MPU）＋ AArch64 小核心（MMU、EL0/EL1、syscall、SMP） |

「通用」的關鍵：ARM 現在其實是**兩個世界**——

- **Cortex-M（M-profile）**：MCU、無 MMU、有 NVIC/SysTick/PendSV，是 RTOS 的主場（FreeRTOS、Zephyr 都在這）。
- **Cortex-A（A-profile, AArch64）**：手機/Raspberry Pi/伺服器，有 MMU、Exception Level、GIC，是「一般 OS」的主場。

不可能用一份組語通吃兩者，所以設計成**可攜的 kernel 核心 + 可替換的 arch 層**。這本身就是很好的 OS 設計練習（Zephyr、FreeRTOS 的 `portable/` 都是這樣做）。

---

## 2. 目標平台

先全部在 QEMU 上做（免硬體、可用 GDB 單步），之後再上實體板。

| 線 | QEMU 機器 | CPU | 之後可上的實體板 |
|---|---|---|---|
| **M 線（主線）** | `mps2-an386` | Cortex-M4F（ARMv7E-M） | STM32 Nucleo-F4xx、任何 M4 板 |
| M 線進階 | `mps2-an505` | Cortex-M33（ARMv8-M，TrustZone） | Raspberry Pi Pico 2（RP2350）、STM32U5 |
| **A 線** | `virt`（`-cpu cortex-a53/a72`） | ARMv8-A AArch64 | Raspberry Pi 4 / 5 |

> 為何 M 線選 `mps2-an386` 而不是 STM32：它是 ARM 官方參考平台，QEMU 上游支援完整（UART、SysTick、NVIC、timer），文件齊全，不必用分支版 QEMU。

---

## 3. 開發環境（原生，不使用 Docker）

支援平台：**macOS（Apple Silicon / Intel）** 與 **Ubuntu 22.04**。

### 安裝

| 用途 | macOS (Homebrew) | Ubuntu 22.04 (apt) |
|---|---|---|
| QEMU | `brew install qemu` | `sudo apt install qemu-system-arm`（已含 `qemu-system-aarch64`） |
| M 線編譯器 | `brew install arm-none-eabi-gcc arm-none-eabi-binutils`（不需 sudo；miniOS 不用 newlib） | `sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi` |
| A 線編譯器 | `brew install aarch64-elf-gcc` | `sudo apt install gcc-aarch64-linux-gnu`（搭配 `-ffreestanding -nostdlib` 當裸機用） |
| GDB | `brew install arm-none-eabi-gdb`；A 線 `brew install aarch64-elf-gdb` | `sudo apt install gdb-multiarch`（M/A 兩線共用） |
| 其他 | `make` 為系統內建（GNU make 3.81） | `sudo apt install make` |

`scripts/setup.sh` 會偵測 `uname -s` 自動執行對應的安裝指令。

### 跨平台相容原則

1. **工具鏈前綴可設定**：Makefile 用 `CROSS_COMPILE ?=`，並自動偵測
   `aarch64-elf-` / `aarch64-linux-gnu-`；GDB 依序找 `gdb-multiarch` → `arm-none-eabi-gdb`。
2. **以兩邊最舊的版本為基準**：
   - GNU make **3.81**（macOS 內建）→ 不用 `$(file ...)`、`.ONESHELL` 等新功能。
   - GCC **10.3**（Ubuntu 22.04 的 `gcc-arm-none-eabi`）→ 不用 C23、只用 `-std=c11`。
   - QEMU **6.2**（Ubuntu 22.04）→ 只用 6.2 已支援的機器；`mps2-an386`、`mps2-an505`、`virt` 皆可。
3. **新版 binutils 的警告**：macOS 上較新的 ld（≥ 2.39）會報「LOAD segment with RWX permissions」，
   linker script 需把 text/data 分段，或加 `-Wl,--no-warn-rwx-segments`（只在支援時加）。
4. **Shell 腳本只用 POSIX 語法**：避免 `sed -i`（BSD 與 GNU 不同）、`readlink -f` 等 GNU 專屬參數。
5. **不依賴 newlib**：自己實作 `printf`、`memcpy` 等，避免兩邊 libc 版本差異（也比較符合學習目的）。
6. **CI 雙平台驗證**：GitHub Actions matrix 跑 `ubuntu-22.04` 與 `macos-latest`，每個 stage 執行 build + QEMU 測試。

### 除錯流程（每一步都要練熟）

```bash
make BOARD=mps2-an386 debug    # 等同 qemu-system-arm -M mps2-an386 -nographic -kernel build/miniOS.elf -s -S
make BOARD=mps2-an386 gdb      # 另開終端機，自動選 gdb-multiarch 或 arm-none-eabi-gdb 並 target remote :1234
```

---

## 4. 目錄結構規劃

```
miniOS/
├── arch/
│   ├── armv7m/        # 向量表、PendSV context switch、SysTick、NVIC
│   ├── armv8m/        # 繼承 armv7m + MPU v8、TrustZone（進階）
│   └── aarch64/       # 例外向量、EL 切換、GIC、generic timer、MMU
├── board/
│   ├── mps2-an386/    # linker script、UART(CMSDK) 驅動、時脈
│   ├── mps2-an505/
│   └── qemu-virt/     # PL011 UART、GICv2/v3 位址
├── kernel/            # 與架構無關：task、scheduler、timer、sync、memory
├── lib/               # 迷你 printf、string、ring buffer
├── include/
├── apps/              # 每一階段的示範程式
├── tests/             # host 端單元測試 + QEMU 整合測試
├── docs/              # 每一階段的筆記（你的複習教材）
└── Makefile           # make BOARD=mps2-an386 run / debug
```

介面原則：`kernel/` **只能**呼叫 `arch_*()` / `board_*()` 介面，例如

```c
void arch_context_switch(struct task *from, struct task *to);
void arch_task_stack_init(struct task *t, void (*entry)(void *), void *arg);
void arch_irq_disable(void); void arch_irq_enable(void);
void board_uart_putc(char c);
void arch_timer_init(uint32_t hz);
```

---

## 5. 階段規劃

每一階段 = 一個 git tag（`stage-00` …）+ `docs/stage-XX.md` 筆記 + 練習題。
建議節奏：每階段 2–5 天。

### Part I — 裸機基礎（對應 mini-arm-os 00–01）

| 階段 | 內容 | 要搞懂的 OS / 架構觀念 |
|---|---|---|
| **00 Boot** ✅ | 向量表、Reset_Handler、手寫 linker script、`.data` 複製、`.bss` 清零、最小 UART 輸出、semihosting 結束 QEMU | 開機流程、ELF section、LMA vs VMA、MMIO 與 volatile |
| **01 printf** | 完整迷你 `printf`（`%d %u %x %s %p`）、console 後端抽象、UART 接收 | 可變參數 `va_list`、為何需要 driver 抽象 |
| **02 Fault** | HardFault handler 印出 stacked registers | 例外進入時硬體自動壓棧的 frame |

### Part II — 行程與排程（對應 mini-arm-os 02–07）

| 階段 | 內容 | 觀念 |
|---|---|---|
| **03 User/Kernel 切換** | 使用 PSP/MSP、Thread mode unprivileged、`SVC` 回到 kernel | 特權等級、雙堆疊、system call 機制 |
| **04 Context Switch** | 手寫組語保存/還原 r4–r11，兩個 task 互相 yield | context 的定義、TCB 設計 |
| **05 Cooperative Multitasking** | task 陣列 + round-robin `yield()` | 合作式排程的優缺點 |
| **06 Timer Interrupt** | SysTick 中斷、tick 計數、`sleep()` | 中斷處理、時間基準 |
| **07 Preemptive** | SysTick 觸發 PendSV 進行搶佔式切換 | 為何用 PendSV（最低優先權、延後切換）、critical section |
| **08 Threads API** | `thread_create/exit/join`、動態 stack 配置 | 執行緒生命週期、殭屍狀態 |
| **09 FPU context** | Lazy FP stacking（M4F） | 擴充 context 的成本與 lazy 技巧 |

### Part III — 走向 RTOS

| 階段 | 內容 | 觀念 |
|---|---|---|
| **10 Priority Scheduler** | 固定優先權 + bitmap O(1) 排程（`CLZ` 指令） | 即時排程、決定性（determinism） |
| **11 同步原語** | spinlock(關中斷)、semaphore、mutex、event flags | race condition、阻塞佇列 |
| **12 Priority Inheritance** | mutex 優先權繼承，重現 Mars Pathfinder 問題 | 優先權反轉 |
| **13 IPC** | message queue、mailbox、中斷安全版 API（ISR → task） | producer/consumer、deferred interrupt work |
| **14 Software Timers & Tickless** | timer wheel / 排序鏈結、tickless idle + WFI | 省電、時間管理 |
| **15 記憶體管理** | 固定大小 memory pool + first-fit heap、stack overflow 偵測（canary） | 碎片化、為何 RTOS 偏好靜態配置 |
| **16 MPU 保護** | 每個 task 的 MPU region，越界觸發 MemManage | 無 MMU 下的隔離 |
| **17 可觀測性 & 測試** | shell（`ps`、`top`、CPU 使用率）、WCET / 中斷延遲量測、排程 trace | RTOS 的可驗證性 |
| **18 ARMv8-M 移植** | 移植到 `mps2-an505`（M33），驗證 arch 抽象層設計 | 可攜性、HAL 設計是否合格 |

> 讀到這裡，可以對照閱讀 FreeRTOS `tasks.c` / `port.c` 與 Zephyr kernel，你會看得懂它們為什麼那樣寫。

### Part IV — AArch64 一般用途 OS 核心（選修，複習「完整 OS」）

| 階段 | 內容 | 觀念 |
|---|---|---|
| **A0 Boot** | `qemu virt`、從 EL2 降到 EL1、PL011 UART | Exception Level |
| **A1 Exceptions** | `VBAR_EL1` 向量表、sync/IRQ handler、ESR 解碼 | 例外模型 |
| **A2 Timer + GIC** | generic timer、GICv2/v3 | 中斷控制器 |
| **A3 共用 kernel** | 把 `kernel/` 排程器接上 `arch/aarch64` | 驗證可攜設計 |
| **A4 MMU** | identity map → higher-half kernel、page table | 虛擬記憶體 |
| **A5 User mode** | EL0 process、`svc` syscall、獨立位址空間 | 行程隔離 |
| **A6 SMP** | PSCI 喚醒多核、per-CPU run queue、spinlock (LDAXR/STLXR) | 多核同步、記憶體順序 |
| **A7 檔案系統（選）** | virtio-blk + 簡易 FS、ELF loader | I/O 與 FS |

### Part V — 上實體板

- M 線：Nucleo-F4 或 Pico 2（RP2350 的 M33），加 `board/` 新增時脈與 UART 驅動即可。
- A 線：Raspberry Pi 4/5（只需改 UART、GIC 位址與開機方式）。

---

## 6. 每一階段的固定產出

1. **程式碼**：可 `make BOARD=xxx run` 執行，並打 tag。
2. **筆記** `docs/stage-XX.md`：問題 → 設計 → 關鍵程式碼 → GDB 觀察記錄。
   每份筆記**必附圖**（Mermaid，GitHub / VS Code 直接顯示）：
   - **架構圖**：本階段模組分層與相依（kernel / 介面 / arch / board / 硬體）
   - **流程圖**：本階段的核心演算法或控制流程（例如開機、context switch、排程決策）
   - 視主題加上：**時序圖**（中斷、task 切換的時間順序）、**記憶體配置圖**、**狀態圖**（task 狀態機）、**堆疊配置圖**
3. **練習題**：例如「把 round-robin 改成 lottery scheduling」、「故意讓 stack overflow 觀察 fault」。
4. **自動測試**：QEMU 加 `-semihosting` 讓測試程式以 exit code 回報結果，接 CI（GitHub Actions）。

---

## 7. 參考資料

- ARMv7-M / ARMv8-M / ARMv8-A Architecture Reference Manual
- *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*（Joseph Yiu）
- *Operating Systems: Three Easy Pieces*（OSTEP，免費線上版）
- FreeRTOS kernel 原始碼、Zephyr kernel 原始碼
- xv6-riscv（概念對照，尤其 Part IV）
- jserv 的 mini-arm-os、rtenv+、「Linux 核心設計」系列講座
