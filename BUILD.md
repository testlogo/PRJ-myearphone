# BR28 SDK 构建过程

## 总览

```
genFileList.c  ──(clang -E)──→  fileList.mk     ← 裁剪源文件列表
                                      │
                        make -f build/Makefile.mk
                           │           │
                        clang        clang
                      (编译 .c)     (编译 .S)
                           │           │
                      objs/*.o ──→ pi32v2-lto-wrapper (LTO 链接)
                           │          │
                     objs/*.bc       sdk.ld  (链接脚本)
                                      │
                              cpu/br28/tools/sdk.elf
                                      │
                              download.bat / download.c
                              (llvm-objcopy 切段 + 打包)
                                      │
                              *.bin + *.fw + update.ufw
```

## 第 0 步：源文件选择（预处理）

```bash
clang -E -P build/genFileList.c -o build/fileList.mk -D__LD__
```

`genFileList.c`（1961 行）本质是一个 C 预处理器模板，根据 `sdk_config.h` / `app_config.h` 的条件宏（`#if TCFG_xxx_ENABLE`）筛选源文件。

例如：

```c
#if TCFG_NS_NODE_ENABLE
c_SRC_FILES += audio/framework/nodes/ns_node.c
#endif
```

预处理后产物 `build/fileList.mk` 被 `build/Makefile.mk` 通过 `include` 引用。

## 第 1 步：编译

```bash
make -f build/Makefile.mk
```

| 项目 | 值 |
|---|---|
| 编译器 | `clang -target pi32v2 -mcpu=r3` |
| 关键标志 | `-flto -Oz -fms-extensions -fprefer-gnu-section` |
| 输出目录 | `objs/`（同名 `.o` + `.bc`，保留源目录结构） |

- `.c` → `objs/**/*.c.o`
- `.S` / `.s` → `objs/**/*.S.o`
- `.cpp` → `objs/**/*.cpp.o`
- 编译时生成 `.d` 依赖文件（`-MMD -MF`）

`-fprefer-gnu-section` 为每个函数/变量生成独立段，供 LTO 链接器裁剪。

## 第 2 步：链接

链接器：`pi32v2-lto-wrapper`（Jieli 定制 LTO 封装器）

- 链接脚本：`cpu/br28/sdk.ld`（2800+ 行，含 maskrom 函数绝对地址）
- 输出：`cpu/br28/tools/sdk.elf`

链接器同时生成：

| 文件 | 说明 |
|---|---|
| `cpu/br28/tools/sdk.elf.o` | 最终链接目标文件 |
| `cpu/br28/tools/sdk.elf.*.bc` | LTO 中间 bitcode（0.0.preopt / 0.2.internalize / 0.4.opt / 0.5.precodegen） |
| `cpu/br28/tools/sdk.elf.objs.txt` | 输入目标文件列表 |
| `cpu/br28/tools/sdk.elf.resolution.txt` | 符号决议数据 |
| `cpu/br28/tools/sdk.map` | 链接 map |

## 第 3 步：后处理（切段 + 打包 + 下载）

```bash
# Windows
cpu/br28/tools/download.bat

# Linux
bash cpu/br28/tools/download.sh
```

源文件 `cpu/br28/tools/download.c` 同时包含 Windows batch（`@echo off` 开头）和 Linux shell（`#!/bin/sh` 结尾），通过 `#ifndef __SHELL__` 切换。

### 3a. 段提取

`llvm-objcopy` 从 `sdk.elf` 按命名段提取：

| 源段 | 输出 | 说明 |
|---|---|---|
| `.text` | `text.bin` | 代码段（临时，后被组装 + 删除） |
| `.data` | `data.bin` | 数据段（临时） |
| `.data_code` | `data_code.bin` | 数据区代码 |
| `.overlay_aec` | `aec.bin` | AEC 覆盖段 |
| `.overlay_aac` | `aac.bin` | AAC 覆盖段 |
| `.overlay_aptx` | `aptx.bin` | aptX 覆盖段 |
| `.common` | `common.bin` | 公共段（临时） |
| `.overlay_bank0..20` | `bank*.bin` | 覆盖 bank（临时） |
| `.moveable_slot` | `mov_slot.bin` | 可移动槽 |
| `.psr_data_code` | `psr_data_code.bin` | PSR 数据代码 |

### 3b. 打包

```bash
# LZ4 压缩 common + aec + aac + banks 为 bank.bin
lz4_packet -dict text.bin -input common.bin 0 aec.bin 0 aac.bin 0 bank*.bin -o bank.bin

# 拼装 app.bin（最终固件镜像）
copy/b text.bin + data.bin + mov_slot.bin + data_code.bin + aec.bin + aac.bin + psr_data_code.bin app.bin

# 清理中间 bin
del bank*.bin common.bin text.bin data.bin bank.bin
```

### 3c. 反汇编

```bash
# elf_to_lst.bat
llvm-objdump -D -address-mask=0x1ffffff -print-dbg sdk.elf > sdk.lst
```

### 3d. 生成最终固件

`download/earphone/download.bat` 调用 `isd_download.exe`，驱动 `download/earphone/` 目录下的固件文件烧录：

| 文件 | 说明 |
|---|---|
| `app.bin` | 组装后的固件主镜像 |
| `br28loader.bin` | bootloader 二进制 |
| `br28loader.uart` | UART 版 bootloader |
| `uboot.boot` / `uboot_no_ota.boot` | 一级 bootloader |
| `uboot.boot_debug` / `uboot_no_ota.boot_debug` | bootloader debug 版 |
| `p11_code.bin` | P11 协处理器代码 |
| `ota.bin` / `ota_debug.bin` | OTA 升级镜像 |
| `jl_isd.bin` / `jl_isd.fw` | ISD 固件格式封装 |
| `update.ufw` | 升级包 |
| `anc_coeff.bin` / `anc_gains.bin` | ANC 系数/增益 |
| `cfg_tool.bin` | 配置工具镜像 |
| `stream.bin` | 流数据 |
| `aalign_dir/` | 对齐资源目录 |

## 完整文件映射：输入 → 输出

| 输入 | → | 输出 |
|---|---|---|
| `apps/**/*.c` | → | `objs/**/*.c.o` + `objs/**/*.c.bc` |
| `build/genFileList.c` + `sdk_config.h` | → | `build/fileList.mk` |
| 所有 `objs/*` + `cpu/br28/sdk.ld` | → | `cpu/br28/tools/sdk.elf` |
| `sdk.elf` | → | `*.bin` (段提取) |
| `sdk.elf` | → | `sdk.lst` (反汇编) |
| `sdk.elf` | → | `sdk.map` (链接 map) |
| `sdk.elf` | → | `sdk.elf.*` (LTO 中间产物) |
| `app.bin` + `uboot*.boot*` + `br28loader.*` | → | `*.fw` + `update.ufw` |
| `download.bat`(`fixbat`) | → | `download.bat.tmp` (转码临时文件) |
| JL 工具 | → | `JL/` (资源文件) |

## 输出产物分类（.gitignore 依据）

```
objs/                 编译中间件
*.o, *.bc             目标文件

cpu/br28/tools/
├── sdk.elf           主输出
├── sdk.elf.*         LTO 中间件
├── sdk.lst / sdk.map 反汇编 / map
├── *.bin             段提取固件
├── *.fw / update.ufw 固件封装
├── uboot*.boot*      bootloader
├── br28loader.uart   UART bootloader
├── JL/               JL 工具产物
├── json.txt          资源描述
└── *.tmp             临时文件

nul                   Windows 重定向
```
