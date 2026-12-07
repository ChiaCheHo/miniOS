# Stage 00 — Boot：從重置到 C 語言

> 目標：在沒有任何作業系統、沒有 libc 的情況下，讓 Cortex-M4 從重置開始執行到 C 函式，
> 並透過 UART 印出訊息、透過 semihosting 結束 QEMU。

```bash
make run     # 執行
make test    # 自動驗證（印出 [PASS] 且 exit code 0）
make debug   # 終端機 1：QEMU 停在第一條指令
make gdb     # 終端機 2：GDB 連線
```

---

## 1. 架構圖

本階段各模組的分層與相依關係。**箭頭代表「呼叫 / 依賴」**，kernel 只透過 `include/miniOS/*.h` 介面往下呼叫。

```mermaid
flowchart TB
    subgraph PORTABLE["可攜層（與架構無關）"]
        direction LR
        MAIN["kernel/main.c<br/>kernel_main()"]
        CONSOLE["lib/console.c<br/>console_puts / puthex"]
        STRING["lib/string.c<br/>memcpy / memset"]
    end

    subgraph IFACE["介面 include/miniOS/"]
        direction LR
        ARCHH["arch.h<br/>arch_exit / arch_halt"]
        BOARDH["board.h<br/>board_uart_init / putc"]
    end

    subgraph ARCH["arch/armv7m（CPU 相關）"]
        direction LR
        VEC["vectors.c<br/>向量表"]
        START["startup.c<br/>Reset_Handler"]
        SEMI["semihost.c<br/>bkpt 0xab"]
    end

    subgraph BOARD["board/mps2-an386（板子相關）"]
        direction LR
        LD["linker.ld<br/>記憶體配置"]
        UART["uart.c<br/>CMSDK UART 驅動"]
    end

    subgraph HW["硬體（QEMU mps2-an386）"]
        direction LR
        CPU["Cortex-M4"]
        UARTHW["UART0 @ 0x40004000"]
        HOST["QEMU semihosting"]
    end

    MAIN --> CONSOLE --> BOARDH --> UART --> UARTHW
    MAIN --> ARCHH --> SEMI --> HOST
    START --> MAIN
    VEC --> START
    CPU -. "重置時讀取" .-> VEC
    LD -. "決定位址" .-> VEC
```

## 2. 記憶體配置圖

`.data` 的初始值存在 ROM（LMA），開機時複製到 RAM（VMA）。數值為實際 `make run` 的輸出。

```mermaid
flowchart LR
    subgraph ROM["ROM 0x00000000（4 MB）"]
        direction TB
        R0["0x00000000 .vectors<br/>[0] 初始 SP = 0x20001008<br/>[1] Reset_Handler = 0x45"]
        R1[".text 程式碼<br/>.rodata 常數字串"]
        R2[".data 的初始值（LMA）<br/>0x00C0FFEE"]
        R0 --- R1 --- R2
    end

    subgraph RAM["RAM 0x20000000（4 MB）"]
        direction TB
        M0["0x20000000 .data（VMA）<br/>data_var"]
        M1["0x20000004 .bss<br/>bss_var（清零）"]
        M2["0x20000008 .stack 4 KB<br/>↑ 往低位址成長"]
        M3["0x20001008 __stack_top<br/>MSP 初始值"]
        M0 --- M1 --- M2 --- M3
    end

    subgraph MMIO["周邊 0x40000000"]
        U["0x40004000 UART0"]
    end

    R2 == "Reset_Handler 複製" ==> M0
```

## 3. 開機流程圖

```mermaid
flowchart TD
    A(["上電 / 重置"]) --> B["硬體：MSP ← 讀 0x00000000"]
    B --> C["硬體：PC ← 讀 0x00000004<br/>bit0=1 → Thumb 模式"]
    C --> D["Reset_Handler()"]
    D --> E{"dst < __data_end ?"}
    E -- 是 --> F["*dst++ = *src++<br/>ROM → RAM"] --> E
    E -- 否 --> G{"dst < __bss_end ?"}
    G -- 是 --> H["*dst++ = 0"] --> G
    G -- 否 --> I["kernel_main()"]
    I --> J["board_uart_init()<br/>BAUDDIV=16, CTRL.TXEN=1"]
    J --> K["印出 banner 與記憶體位址"]
    K --> L{"data_var == 0xC0FFEE<br/>且 bss_var == 0 ?"}
    L -- 是 --> M["印出 [PASS]<br/>arch_exit(0)"]
    L -- 否 --> N["印出 [FAIL]<br/>arch_exit(1)"]
    M --> O["bkpt 0xab（SYS_EXIT）"]
    N --> O
    O --> P(["QEMU 結束，回傳 exit code"])
```

## 4. 時序圖：誰在什麼時候做什麼

```mermaid
sequenceDiagram
    participant Q as QEMU
    participant C as Cortex-M4
    participant R as Reset_Handler
    participant K as kernel_main
    participant U as UART0
    Q->>Q: 載入 miniOS.elf 到 0x0
    Q->>C: 重置
    C->>C: MSP = vector[0]，PC = vector[1]
    C->>R: 跳到 Reset_Handler
    R->>R: 複製 .data、清零 .bss
    R->>K: 呼叫
    K->>U: 寫 CTRL / BAUDDIV
    loop 每個字元
        K->>U: 輪詢 STATE.TXFULL，寫 DATA
        U-->>Q: 輸出到終端機
    end
    K->>C: bkpt 0xab（r0=SYS_EXIT）
    C->>Q: semihosting 呼叫
    Q->>Q: 以 exit code 0 結束
```

## 5. 建置流程圖

```mermaid
flowchart LR
    SRC["*.c"] -- "arm-none-eabi-gcc -c" --> OBJ["*.o"]
    OBJ -- "gcc -nostdlib -T linker.ld" --> ELF["miniOS.elf"]
    LDS["linker.ld"] -.-> ELF
    ELF --> MAP["miniOS.map<br/>符號位址表"]
    ELF -- "qemu-system-arm -kernel" --> RUN["QEMU 執行"]
    ELF -- "objdump -d" --> DIS["反組譯"]
```

---

## 6. 關鍵觀念

### 6.1 Cortex-M 為什麼不需要組語開機
ARMv7-M 規定向量表的第 0 格是**初始堆疊指標**，第 1 格是**重置處理函式**。
硬體會先自動設好 SP，所以 `Reset_Handler` 一進來就能用堆疊、能呼叫函式，可以直接用 C 寫。
（對照：Cortex-A 重置後 SP 未定義，必須先用組語設定，Part IV 會看到。）

### 6.2 LMA 與 VMA
| | `.data` | `.bss` |
|---|---|---|
| 內容 | 有初始值的全域變數 | 沒初始值（或初始為 0）的全域變數 |
| 存在 ROM？ | 是（初始值） | 否（只記錄大小） |
| 開機時 | ROM → RAM 複製 | RAM 清零 |

可以打開 `build/mps2-an386/miniOS.map` 搜尋 `.data`，會看到 `load address`。

### 6.3 為什麼 freestanding 還要自己寫 `memcpy`
GCC 文件規定 freestanding 環境仍必須提供 `memcpy`/`memmove`/`memset`/`memcmp`，
因為編譯器可能把迴圈或結構指定轉成對它們的呼叫。不用 libc，就得自己寫（`lib/string.c`）。

### 6.4 `volatile` 與 MMIO
UART 暫存器是記憶體映射 I/O。沒有 `volatile`，編譯器可能把 `while (state & TXFULL)` 的讀取提到迴圈外，變成死迴圈。

### 6.5 Thumb bit
`kernel_main @ 0x00000125`：位址最低位元是 1，代表 Thumb 指令集。Cortex-M **只支援 Thumb**，
若向量表內位址 bit0 為 0，CPU 會立刻觸發 UsageFault（INVSTATE）。

---

## 7. GDB 觀察記錄

```text
(gdb) x/2wx 0
0x0 <vector_table>:  0x20001008  0x00000045     ← [0]=初始 SP，[1]=Reset_Handler+1
(gdb) info reg sp pc
sp  0x20001008                                   ← 硬體已經從 vector[0] 載入
pc  0x44 <Reset_Handler>
(gdb) c
Breakpoint 2, kernel_main () at kernel/main.c:38
(gdb) p/x data_var
$1 = 0xc0ffee                                   ← .data 複製成功
(gdb) p bss_var
$2 = 0                                          ← .bss 清零成功
```

建議自己再做一次：在 `Reset_Handler` 停下時先 `p/x data_var`（此時 RAM 還是垃圾或 0），
`n` 幾步走完複製迴圈後再看一次。

---

## 8. 練習題

1. 把 `startup.c` 的 `.data` 複製迴圈註解掉，`make test` 會怎樣？為什麼？
2. 把 `vector_table[1]` 改成 `(vector_t)((uint32_t)Reset_Handler & ~1u)`，用 GDB 觀察發生什麼事（提示：`info reg xpsr`，看 T bit）。
3. 把 `STACK_SIZE` 改成 `16`，然後在 `kernel_main` 宣告一個大的區域陣列，觀察堆疊溢位會蓋到哪裡（提示：stack 往低位址長，下面是 `.bss`）。
4. 把 `uart.c` 的 `volatile` 拿掉，改用 `-O2` 編譯，用 `make disasm` 比較 `board_uart_putc` 的組語差異。
5. 執行 `make size` 與打開 `miniOS.map`，找出 `.rodata` 中的 `"0123456789abcdef"` 放在哪個位址。

## 9. 下一步
Stage 01：寫一個真正的 `printf`（`%d %x %s %p`），並把 UART 驅動整理成可替換的 console 後端。
