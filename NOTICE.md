# 署名、代码谱系与第三方开源声明 (`NOTICE`)

本文件依据 **Apache License 2.0** 第 4 条、**GNU AGPL-3.0** 第 4–7 条及 **SIL Open Font License 1.1** 的再分发规范编写。任何源码或二进制（`ezgb.dat`）的再分发均请随附本文件、`LICENSE-APACHE-2.0`、`LICENSE-AGPL-3.0` 及 `licenses/` 目录下的组件许可证文本。

## 1. 本仓库的双重开源协议 (`Apache-2.0 OR AGPL-3.0`)

- **项目仓库**：[xzy50/ezgb-mod-zhcolor](https://github.com/xzy50/ezgb-mod-zhcolor)
- **SPDX 许可标识**：`Apache-2.0 OR AGPL-3.0-only`
- **授权规则**：
  1. 底层原版代码（`stock-1.06`）由 **EZ-Flash 官方团队**以 **[Apache License 2.0](LICENSE-APACHE-2.0)** 授权开放。
  2. 上游改进代码（[lukesau/ezgb](https://github.com/lukesau/ezgb) 的 `kernel/mod-1.06` 目录）由原作者 **Luke Esau** 以 **`Apache License 2.0` 或 `GNU AGPL-3.0` 双重许可（at your choice）** 授权开放。
  3. 本项目（`xzy50/ezgb-mod-zhcolor`，Copyright © 2026 xzy50）在此基础上由 AI 生成并编译校验的全部新增与修改代码（`source/ui_zh*.c`、`source/ui_zh_fast.s`、`source/s4_pages.c`、`source/list_zh.c`、`source/s4_assets.*`、`tools/gen_s4_assets.py`、`tools/gen_zh_str.py`、`build.sh` 等）同样以 **[Apache License 2.0](LICENSE-APACHE-2.0) 或 [GNU AGPL-3.0](LICENSE-AGPL-3.0) 双重许可（任选其一）** 授权。
  4. 因此，下游使用者、社区开发者或硬件厂商既可以选择按宽松的 **`Apache-2.0`** 条款使用本仓库，也可以选择按强开源传染性的 **`AGPL-3.0`** 条款使用本仓库（无论选择哪一种，下文所列的内置第三方字体与运行库组件均保持其各自独立许可证不变）。

## 2. 上游代码谱系与修改声明

| 层级 | 来源项目 | 原始版权与许可证 | 本仓库保留的许可证文本与档案 |
| :--- | :--- | :--- | :--- |
| 第一代底座 | **EZ-Flash Team — `kernel/stock-1.06`**（2026-11-18 官方提供给社区归档的 `1.06` 原版 C 源码） | `Apache License 2.0` | [`LICENSE-APACHE-2.0`](LICENSE-APACHE-2.0) |
| 第二代上游 | **Luke Esau — [lukesau/ezgb (`kernel/mod-1.06`)](https://github.com/lukesau/ezgb)**（Copyright © 2020–2026 Luke Esau） | `Apache-2.0 OR AGPL-3.0` | [`LICENSE-APACHE-2.0`](LICENSE-APACHE-2.0)、[`LICENSE-AGPL-3.0`](LICENSE-AGPL-3.0) & [`docs/UPSTREAM-mod-1.06-README.md`](docs/UPSTREAM-mod-1.06-README.md) |
| 第三代定制 | **[xzy50/ezgb-mod-zhcolor](https://github.com/xzy50/ezgb-mod-zhcolor)**（Copyright © 2026 xzy50，AI 生成与交叉编译） | `Apache-2.0 OR AGPL-3.0` | [`LICENSE-APACHE-2.0`](LICENSE-APACHE-2.0) & [`LICENSE-AGPL-3.0`](LICENSE-AGPL-3.0) |

依据 `Apache License 2.0` 第 4(b) 条声明：本项目对继承自 `stock-1.06` 与 `kernel/mod-1.06` 的多处源文件（包括 `source/main.c`、`source/sdlist.c`、`source/Bank_fun.c`、`source/RTC.c`、`source/ezcfg.c`、`source/setpage.c`、`source/rommenu.c`、`source/savemgr.c`、`source/msgbox.c`、`source/textview.c`、`source/UI.c`、`makefile`）进行了修改，用于接入 CGB 全彩「默认主题」立体图形外壳、全套中文界面与 `Fusion12` 双字号字库渲染、`1px` 跑马灯、可打断快速翻页以及独立仓库构建支持。

## 3. 内置字体点阵组件声明

### 3.1 Fusion Pixel Font 12px & 10px（`SIL Open Font License 1.1`）

- **版权所有**：Copyright © 2022, TakWolf (<https://takwolf.com>)
- **上游地址**：<https://github.com/TakWolf/fusion-pixel-font>
- **涉及文件**：`source/font/hzk12_0.bin` 至 `hzk12_11.bin`（12px GBK 汉字点阵 `Fusion12`，共 7,478 字）、`source/asc12x6.c` 及 `source/ui_zh*.c` / `source/s4_assets.*` 中内联的 10px 中文 UI 字形点阵。
- **许可证全文**：[`licenses/LICENSE-OFL-1.1`](licenses/LICENSE-OFL-1.1)
- **合规条款说明**：依据 `SIL OFL-1.1`，字体点阵允许自由修改、嵌入固件/ROM 并与任意许可证的软件捆绑再分发；但**不得将字体或点阵本身单独作为字体商品出售**，且提取或修改后的衍生字库文件不使用保留字体名称 `"Fusion Pixel"` 命名。

### 3.2 Tamzen Font 12px（仅英文构建 `LANG=en` 使用）

- **上游来源**：继承自 `lukesau/ezgb`（`kernel/mod/font12/`），源自 Scott Fial 的 Tamzen / Tamsyn 像素字体。
- **涉及文件**：`tools/font12/font12.txt`、`tools/font12/font12_dv.txt`（中文主版 `LANG=zh` 不编译亦不链接该组件）。
- **许可证全文**：[`licenses/LICENSE-Tamzen`](licenses/LICENSE-Tamzen)

## 4. AI 生成的原创 CGB 全彩像素资产声明

本内核「默认主题」使用的全套 CGB 5-bit RGB555 调色板、右侧「文件 / 最近 / 设置」三标签图标（黄金文件夹、青色正圆时钟、紫色八齿齿轮）、行首青色 `>` 箭头光标、紫色 `.gbc` / 蓝色 `.gb` 游戏卡带与金色五角星图标、底部横置「SD卡」状态图标及立体 `[A][B]` / `SELECT` / `START` 按键标，均由 AI 编写的 [`tools/gen_s4_assets.py`](tools/gen_s4_assets.py) 以纯代码像素矩阵原创生成并导出为 `source/s4_assets.c` / `source/s4_assets_b1.inc` / `source/s4_tab_home.inc`，**未提取或包含任何任天堂或第三方商业游戏的受版权保护美术素材、商标或 BIOS 数据**。

## 5. 文件系统与编译运行库声明

- **FatFs (`R0.11a`)**：`source/ff*.c`、`source/ff.h`、`source/ffconf.h`、`source/diskio.h`、`source/integer.h`、`source/ccsbcs.c`、`source/cc936_zh.c` 由 ChaN 开发（Copyright © 2015, ChaN，<https://elm-chan.org/fsw/ff/>），遵循各源文件头部保留的 ChaN 单条款 BSD 风格许可（源码分发保留文件头版权声明即可）。
- **GBDK-2020 `4.5.0` 运行库与 `source/drawing.s`**：编译采用 [GBDK-2020 4.5.0](https://github.com/gbdk-2020/gbdk-2020)（SDCC `4.5.1 #15267 sm83`），其中 `source/drawing.s` 及链接的标准运行库遵循 **`GPLv2 + Linking Exception`（运行库链接例外）**，允许与任意开源协议（含 `Apache-2.0` 与 `AGPL-3.0`）的 ROM 代码静态链接而不产生传染约束，许可证全文见 [`licenses/LICENSE-GPLV2-LE`](licenses/LICENSE-GPLV2-LE)。

## 6. 不含固件刷写包与商业 ROM 及硬件兼容性免责声明

- 本仓库及配套 Release 压缩包**不包含任何改写烧录卡内部 Flash / FPGA 的固件刷写镜像（如 `Update_FW*.gb`）**，亦**不包含任何商业游戏 ROM 或存档**。
- 本项目为社区独立非官方开源项目，与 EZ-Flash 官方及任天堂（Nintendo）无任何隶属或授权关系；文中提及的 EZ-Flash、Game Boy、Game Boy Color 等名称均为其各自权利人的商标，仅用于说明软硬件适用范围。
- 本内核主要面向刷写了社区彩色定制固件（上游已公开发布的 `lukesau/ezgb` `FW5-mod`，或基于上游 GitHub 仓库源码自行编译的 `FW6` 固件 Mod）的 GBC 彩色模式环境设计并测试通过；**在初代 GB / GBP 等黑白主机或官方原版未改 `FW5 / FW6` 固件导致的 DMG 四灰阶单倍速兼容模式下，不保证界面显示正常，亦不保证操作与滚动的流畅度**。
- 本软件按“现状（AS IS）”提供，不附带任何明示或暗示担保；装卡前请备份原 `ezgb.dat` 与 `/SAVER` 存档目录，使用风险自负。
