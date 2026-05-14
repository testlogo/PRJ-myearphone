# REASONIX.md — Jieli BR28 TWS 耳机 SDK

## Stack

- **Target**: Jieli pi32v2 CPU (BR28 series), clang + LTO-wrapper cross-compiler
- **Language**: C99 with MS extensions (`#pragma bss_seg/data_seg/code_seg`)
- **RTOS**: Jieli proprietary multitask scheduler (static `task_info_table[]`)
- **BT**: Classic (A2DP/AVRCP/HFP/SPP) + BLE dual-mode, 1T2, TWS
- **Audio**: ANC / AEC / CVP / EQ / KWS / PLC

## Layout

| Dir | Purpose |
|---|---|
| `apps/earphone/` | 耳机主应用 — BT/BLE/电量/按键/充电/模式/LED |
| `apps/earphone/board/br28/` | 板级配置 & 查理复用 LED 驱动 (`charlieplex_led.c`) |
| `apps/common/` | 共用模块 (cJSON, debug, device, update) |
| `interface/` | HAL — 驱动/蓝牙栈/媒体框架/FS (头文件 + 预编译 .a) |
| `audio/` | 音频算法 (ANC, CVP, AEC, EQ, KWS, 音效) |
| `cpu/br28/` | 芯片BSP — setup.c, sdk.ld, periph, liba/*.a (预编译库) |
| `build/` | 构建 — Makefile.mk, genFileList.c, include_dir.txt |
| `tools/utils/` | 构建工具 (make, rm, fixbat, mkdir_win) |

## Config hierarchy

```
sdk_config.h          ← 功能开关 (TCFG_xxx_ENABLE) + 引脚宏
  └─ board_ac701n_demo_cfg.h ← 硬件引脚/外设参数
     └─ board_ac701n_demo_global_build_cfg.h ← 构建后处理参数
app_config.h          ← 应用层配置 (温度/充电/音效等)
sdk_config.c          ← 板级数据 (battery curve, key table, touch cfg)
```

**⚠️ `sdk_config.h` 中 `// ------------xxx.json------------` 标记被 JLStudio 工具自动解析，不要改其格式。**

## Commands

```bash
make                # 编译 + 下载 (生成 cpu/br28/tools/sdk.elf)
make VERBOSE=1      # 显示编译详细命令
make clean          # 删除 objs/ + sdk.elf
make format_flash   # 全片擦除 + 编译下载
make format_vm      # 擦除 VM 区 + 编译下载
```

编译分两步：`genFileList.c` 预处理生成 `fileList.mk`（按配置裁切文件列表），再 `make -f build/Makefile.mk`。

## Charlieplexing LED (custom addition)

2 IO + GND 查理复用驱动 4 颗电量指示灯。文件：`apps/earphone/board/br28/charlieplex_led.{c,h}`。

| Macro | Value | Note |
|---|---|---|
| `TCFG_CHARLIEPLEX_LED_ENABLE` | 1 | 查理复用总开关 |
| `TCFG_CHARLIEPLEX_LED_IO_A` | `IO_PORTB_04` | PB4 |
| `TCFG_CHARLIEPLEX_LED_IO_B` | `IO_PORTB_02` | PB2 |
| `TCFG_CHARLIEPLEX_LED_LEVEL_NUM` | 4 | 灯数 |

LED 接线（PB4 + PB2 + GND 三线）：

```
LED1: PB4(+) → GND(-)   LED2: PB2(+) → GND(-)
LED3: PB4(+) → PB2(-)   LED4: PB2(+) → PB4(-)
```

API：`charlieplex_led_init()` → `charlieplex_led_set_level(n)` (n=0..4)，开机在 `app_main.c` 调用，电量变化在 `battery_level.c:vbat_check()` 调用。

## Conventions

- **TCFG_ 前缀宏** = 功能开关，`ENABLE_THIS_MOUDLE`/`DISABLE_THIS_MOUDLE` = 1/0
- **自定义段**：每个 `.c` 文件头部用 `#pragma bss_seg/data_seg/const_seg/code_seg` 指定命名段（供 overlay / LTO 链接器）。
- **任务静态注册**：`task_info_table[]` 在 `app_main.c` 编译期定义所有 RTOS 任务 (name/prio/stack/qsize)。
- **消息驱动**：应用层通过 `app_send_message()` / `batmgr_send_msg()` 发送 `int[4]` 消息，处理器在 `app_default_msg_handler.c` / `led_ui_msg_handler.c` 分发。
- **预编译库**：`cpu/br28/liba/*.a` (btstack, btctrler, cpu, aec, media…) — 只可配置不可改源码。

## Watch out for

- **Windows 路径硬编码**：`download.bat` / `download.c` 引用 `C:\JL\pi32\bin\`，Linux 需改路径。
- **`download.bat` 编码**：Makefile 用 `fixbat.exe` 做 utf8→gbk 转换，编辑后直接保存中文会乱码。
- **`sdk_config.h` 自动同步**：JLStudio 解析 `// ------------xxx------------` 格式标记，格式破坏则双向同步失效。
- **sdk.ld 2800+ 行**：包含 maskrom 函数绝对地址，不要随意修改地址值。
- **`sys_timer_add` 是线程同步的**：timer 回调在 `add` 它的线程内执行，不要在 ISR 里 `add`。
- **查理复用 LED 依赖 200Hz 定时器**：CPU deep sleep 时会停扫，充电/active 态正常。
