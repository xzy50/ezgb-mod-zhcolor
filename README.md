<div align="center">

# EZ-Flash Junior 中文彩色定制内核 (`ezgb-mod-zhcolor`)

**Maintained by [xzy50](https://github.com/xzy50) · 开源谱系 · 素材合规审计 · 100% AI 编译构建 · 社区彩色固件与灰阶兼容全解**

[![License: Apache-2.0 OR AGPL-3.0](https://img.shields.io/badge/License-Apache--2.0_OR_AGPL--3.0-1e6b38.svg)](#二相关素材来源与合法性审计apache-20--agpl-30-双协议--100-原创图标)
[![Target: GBC + 社区彩色固件](https://img.shields.io/badge/Target-GBC_%2B_Community_Color_FW_Mod-6e4fa0.svg)](#四测试环境社区彩色固件版本与原版固件黑白机四灰阶专门板块)
[![AI Built: GBDK-2020 4.5.0 / SDCC 4.5.1](https://img.shields.io/badge/AI_Built-GBDK--2020_4.5.0_%2F_SDCC_4.5.1-1c5d68.svg)](#三ai-构造内核全量代码生成与-32-bank-交叉编译技术实况)
[![Single File: 512 KB / 32 Banks](https://img.shields.io/badge/ezgb.dat-512_KB_(32_Banks)_Fusion12-8a5a36.svg)](#七快速装卡使用与本地复现编译)

<img src="docs/shots/00-hero-gbc.jpg" alt="Game Boy Color 与 EZ-Flash Junior 运行载体展示" width="760" />

</div>

`ezgb-mod-zhcolor`（由 **[xzy50](https://github.com/xzy50)** 整理发布）是面向 **刷写了社区彩色定制固件的 EZ-Flash Junior（在 Game Boy Color 主机上运行）** 的全中文、CGB 全彩立体界面定制内核（机内系统版本信息页标识为 `内核版本: v1.06c` · `界面主题: 默认主题` · `系统字库: Fusion12`）。本项目承袭自 EZ-Flash 官方团队以 **Apache-2.0** 开放的 `stock-1.06` 原版源码与社区开源上游 [lukesau/ezgb (`kernel/mod-1.06`)](https://github.com/lukesau/ezgb)，**全部新增定制 C / SM83 汇编代码、像素资产生成脚本及发布二进制均由 AI 生成并完成交叉编译校验**，以 **`Apache-2.0 OR AGPL-3.0` 双重开源协议**发布。单个 `ezgb.dat` 文件放入 TF（microSD）卡根目录即可即插即用，无需任何外挂字库文件。

| 单文件免外置资源 | 双字号黑体像素字库 | 连续可打断快速翻页 | CGB 硬件全彩界面 | 发布版 `ezgb.dat` SHA-256 |
| :---: | :---: | :---: | :---: | :--- |
| **`512 KB`** (`32 Banks`) | **`Fusion12`** (`7,478 字 12/10px`) | **`17.34 页/秒`** (`CGB 2×`) | **`8 BG + 8 OBJ`** (`默认主题`) | `3447e9a4a16976b04df96bfeb88f80df4908d60d9b014e5a267ba498eed0e324` |

> [!NOTE]
> ### 维护状态说明：本作品纯属个人兴趣使用AI制作与分享，目前无精力进行后续更新或长期维护
> **仓库已完整公开全部源码与一键构建脚本（`./build.sh`），基于 `Apache-2.0 / AGPL-3.0` 双重开源协议，欢迎大家自行下载编译构建或 Fork 二次开发。**

> [!CAUTION]
> ### **安全声明：请勿使用本项目更新烧录卡固件。如有损坏，概不负责。**
>
> 本项目**仅产出 TF 卡根目录上的内核文件 `ezgb.dat`**，由烧录卡已有的 `stage1` 引导层在开机时从存储卡加载执行，全程**不刷写卡带内部 Flash 或 FPGA 固件**；仓库内不包含任何固件镜像或刷写工具。替换前请务必先备份 TF 卡原有的 `ezgb.dat` 以及整个 `/SAVER` 存档文件夹。

**章节快速导航**：
>[一、开源项目渊源与 `1.06c` 对比](#一从哪个开源项目而来官方-stock-1.06-源码谱系与中文版-106c-对比)

>[二、素材来源与合法性审计](#二相关素材来源与合法性审计apache-20--agpl-30-双协议--100-原创图标)

>[三、AI 代码生成与 32-Bank 编译实况](#三ai-构造内核全量代码生成与-32-bank-交叉编译技术实况)

>[四、社区彩色固件与四灰阶/黑白机专门板块](#四测试环境社区彩色固件版本与原版固件黑白机四灰阶专门板块)

>[五、原生运行画面图鉴与交互特色](#五内核特色与原生模拟器运行界面全览)

>[六、22 项全量功能核对总表](#六原来内核已有功能-vs-本定制内核新增特色22-项全量核对表)

>[七、快速装卡与本地编译](#七快速装卡使用与本地复现编译)

## 一、从哪个开源项目而来：官方 `stock-1.06` 源码谱系与中文版 `1.06c` 对比

本项目的代码谱系清晰可溯，完整保留三代开源许可链条：

<div align="center">
  <img src="docs/shots/15-lineage-arch.png" alt="从官方 stock-1.06 到 lukesau/ezgb mod-1.06 再到 xzy50/ezgb-mod-zhcolor 的三代源码谱系图" width="920" />
</div>

1. **第一代 · 官方原版源码（`kernel/stock-1.06`，`Apache License 2.0`）**：由 **EZ-Flash 官方团队**于 `2026-11-18` 提供给社区归档的原封 C 源码（比官网 `2026-11-27` 放出的正式版 `1.06e / 1.06c` 早几天）。官方 `stock-1.06` 自带英文版（10 Banks / `1.06e`）与中文版（30 Banks = 480 KB / `1.06c`）两套构建目标，其中 `1.06c` 内置传统 `HZK12` 宋体字库与 `CP936` 码表以显示中文游戏文件名，而顶部标签栏（`SD / SET / HELP`）、底栏按键、设置页与提示弹窗均为单色黑白线框与英文界面。
2. **第二代 · 社区开源上游（[lukesau/ezgb · `kernel/mod-1.06`](https://github.com/lukesau/ezgb)，`Apache-2.0 OR AGPL-3.0` 双许可）**：开发者 `lukesau` 将 `Bank 0` 常驻代码解耦腾出约 `7.3 KB` 空间，完善了中文名游戏 `.sav` 存档创建与自动建立 `/SAVER` 目录，并新增多槽位按日期存档备份、单游戏快捷菜单、星标收藏置顶、开机快启、SD 卡时钟备份、英文文本查看器及 SGB 引导包等功能。
3. **第三代 · 本定制内核（[`xzy50/ezgb-mod-zhcolor`](https://github.com/xzy50/ezgb-mod-zhcolor)，`Apache-2.0 OR AGPL-3.0` 双许可）**：在 `kernel/mod-1.06` 基础上**全程由 AI 生成新增定制代码并交叉编译校验**，打造全套菜单与弹窗 100% 中文闭环、换装高辨识度 `Fusion12` 双字号黑体像素字库、构建原创 CGB 全彩「默认主题」立体图形外壳（右侧「文件 / 最近 / 设置」纵向三标签与底部联动状态栏），并提供 `1px` 微步平滑跑马灯与 `17.34 页/秒` 可打断快速翻页体验。

### 三代内核同场景 1:1 原生运行画面与特性对比

| 对比基准 A · 官方中文版 `stock 1.06c` | 对比基准 B · 社区上游 `lukesau/ezgb (mod-1.06)` | 本定制内核 · `ezgb-mod-zhcolor`（默认主题） |
| :---: | :---: | :---: |
| <img src="docs/shots/09-compare-stock106c.png" alt="官方原版 1.06c 界面" width="260" /> | <img src="docs/shots/10-compare-upstream106.png" alt="上游 mod-1.06 界面" width="260" /> | <img src="docs/shots/01-files.png" alt="本定制内核主界面" width="260" /> |
| 原生支持中文游戏名；系统 UI 为英文单色黑白框 | 新增存档备份与星标快启；系统标签与菜单仍为单色英文 | **全界面 100% 汉化 + CGB 全彩「默认主题」立体外壳** |

| 对比维度 | 官方中文版 `stock 1.06c` | 上游 `lukesau/ezgb (mod-1.06)` | 本定制内核 (`ezgb-mod-zhcolor`) |
| :--- | :--- | :--- | :--- |
| **菜单与弹窗语言** | 文件列表支持中文名；顶部标签（`SD/SET/HELP`）、底栏与设置项为英文 | 文件列表支持中文名；标签栏、底栏与新增的存档/快捷菜单全部为英文 | **右侧「文件 / 最近 / 设置」标签、底部状态栏、11 项设置、单游戏「菜单」、「存档备份管理」与确认框 100% 全中文** |
| **界面色彩与图标** | 单色黑白双横线与 1px 黑框，`DIR` 文本标记 | 单色黑白线框与单色小图标 | **原创 CGB 全彩「默认主题」立体外壳 + 青色 `>` 光标 / 黄金文件夹 / 金色星标 / 紫(`.gbc`)蓝(`.gb`)卡带 / 横置「SD卡」图标** |
| **中英像素字库** | 传统宋体 `HZK12` 点阵 | 传统宋体 `HZK12` 点阵 | **`Fusion12`（7,478 字 12px GBK 黑体）+ 10px 紧凑 UI 黑体字库单文件内联** |
| **长文件名展示** | 按整字符跳动且滚出整行空白 | 超长截断或整字跳动 | **选中停顿后触发每 2 帧 `1px` 平滑跑马灯，尾字完整显露即停驻 1.0 秒后复位、按键即时打断** |
| **列表翻页与加载反馈** | 常规逐行刷新 | 常规整屏重绘 | **SM83 汇编字模合成 + WRAM 8 行离屏刷新（CGB 2× 连续翻页 `17.34 页/秒`）+「载入中... / 正在加载...」提示框** |
| **版本信息页面** | 英文 `HELP (ver: FWx K1.06c)` | 英文 `HELP` 页附加构建号 | **独立 5 行中文「系统版本信息」页（硬件固件 / 内核版本 / 界面主题 / 系统字库 / 存储速率）** |

## 二、相关素材来源与合法性审计：`Apache-2.0 / AGPL-3.0` 双协议 + 100% 原创图标

<div align="center">
  <img src="docs/shots/16-pixel-spritesheet.png" alt="tools/gen_s4_assets.py 原创像素精灵网格蓝图与模拟器状态栏按键采样" width="860" />
</div>

本仓库及编译产物 `ezgb.dat` 中的每一项代码、字库、像素图标与运行库均经过逐项合规溯源，**不包含任何任天堂私有 BIOS 代码或任何第三方商业游戏美术提取素材**（文档中所有列表演示条目亦全部采用合法开源/自制 GB/GBC 程序）：

| 审计模块 | 上游来源 / 生成方式 | 许可证类型 | 合规结论与本仓库存档位置 |
| :--- | :--- | :--- | :--- |
| **1. 核心代码谱系** | `stock-1.06` → [lukesau/ezgb (`kernel/mod-1.06`)](https://github.com/lukesau/ezgb) → `xzy50/ezgb-mod-zhcolor` AI 新增模块 | **`Apache-2.0 OR AGPL-3.0`** | **双协议任选其一**：根目录并列附带 [`LICENSE-APACHE-2.0`](LICENSE-APACHE-2.0)、[`LICENSE-AGPL-3.0`](LICENSE-AGPL-3.0) 与 [`NOTICE.md`](NOTICE.md) |
| **2. 双字号中文像素字库** | [TakWolf / 缝合像素字体 (`Fusion Pixel`)](https://github.com/TakWolf/fusion-pixel-font)（12px 7,478 字 + 10px UI 字形） | **`SIL OFL-1.1`** | **允许静态嵌入固件/ROM 二进制分发**（仅禁止单独售卖字体本身）；全文见 [`licenses/LICENSE-OFL-1.1`](licenses/LICENSE-OFL-1.1) |
| **3. 全部彩色图标与外壳切片** | 本项目 AI 编写 [`tools/gen_s4_assets.py`](tools/gen_s4_assets.py) 确定性像素矩阵生成 | **`Apache-2.0 OR AGPL-3.0`** | **100% 原创自绘**：含 `6×9` 青色 `>` 光标、文件夹/时钟/八齿齿轮、紫/蓝卡带、金星标、横置「SD卡」与立体按键标 |
| **4. FAT32 与 CP936 文件系统** | [ChaN FatFs (`R0.11a`)](https://elm-chan.org/fsw/ff/doc/appnote.html) | **1-Clause BSD 风格宽松许可** | 源码保留文件头版权声明即可，固件二进制免额外文档义务（FAT LFN 早期专利均已过期，未启用受限的 exFAT） |
| **5. 编译工具链与绘图运行库** | [GBDK-2020 `4.5.0`](https://github.com/gbdk-2020/gbdk-2020/blob/develop/LICENSE)（SDCC `4.5.1 sm83`）及 `source/drawing.s` | **`GPLv2 + Linking Exception`** | 运行库链接例外条款明确允许静态链接至任意协议的 ROM 二进制而无传染约束；全文见 [`licenses/LICENSE-GPLV2-LE`](licenses/LICENSE-GPLV2-LE) |
| **6. 商业 IP 与固件刷写边界** | 纯菜单引导程序 `ezgb.dat`（`524,288` B） | **纯净边界核验** | **0 字节私有 BootROM · 0 字节商业游戏 ROM · 0 固件刷写包**（英文构建备用的 Tamzen 字源许可存放在 [`licenses/LICENSE-Tamzen`](licenses/LICENSE-Tamzen)） |

## 三、AI 构造内核：全量代码生成与 32-Bank 交叉编译技术实况

> **100% AI 代码生成与编译声明**：除继承自官方 `stock-1.06` 与上游 `lukesau/ezgb (kernel/mod-1.06)` 的基础框架外，**本项目全部新增定制 C 源码、SM83 汇编高速字模合成模块（`ui_zh_fast.s`）、Python 像素精灵与字库打包脚本（`gen_s4_assets.py` / `gen_zh_str.py`）、独立化构建脚本以及最终发布的 `ezgb.dat` 二进制镜像，100% 均由 AI 在 Linux 构建沙箱中编写、交叉编译并经周期级硬件模拟测试生成**。

### 1. AI 四阶段自动化构建流水线

| 阶段 01 · 32-Bank 空间规划 | 阶段 02 · 代码化美术编译 | 阶段 03 · 双倍速汇编渲染 | 阶段 04 · 编译门禁与周期模拟 |
| :--- | :--- | :--- | :--- |
| 在 `512 KB (32 × 16 KB)` 空间内统筹 58 个目标模块：常驻 `Bank 00` 严控在 `88.6%` 水位，将全彩外壳、11 项中文设置、12px GBK 字库与 CP936 码表均衡排布至 `Bank 01–31`。 | 通过 `tools/gen_s4_assets.py` 与 `gen_zh_str.py` 直接编译生成 GBC 原生 `2bpp` 图标矩阵、右侧三标签预烘焙切片、`RGB555` 调色板与 GBK 中文文案宏表。 | 编写 `ui_zh_fast.s` 高速 SM83 汇编字模合成核与 `list_zh.c` WRAM 8 行离屏缓存整屏刷新管线，配合 `1px` 微步跑马灯实现 `17.34 页/秒` 可打断翻页。 | 自动执行 38 项中文弹窗宽度静态校验、58 个 `.o` 模块双重时间戳与跨 Bank 越界门禁，并在 CGB 双倍速与非 CGB 四灰阶周期模拟器中遍历核验全部页面。 |

### 2. 交叉编译工具链与构建参数

| 构建要素 | 实际编译采用的版本与配置 |
| :--- | :--- |
| **编译器前端与后端** | **GBDK-2020 `4.5.0`**（`lcc` 驱动，Linux x86_64）+ **SDCC `4.5.1 #15267 (Linux)`**（Sharp `sm83` 后端，汇编器 `sdasgb`，链接器 `sdldgb` / `bankpack` / `makebin`） |
| **资产与前处理脚本** | **Python `3.11`** — 运行 `tools/gen_s4_assets.py`、`tools/gen_zh_str.py` 及 `tools/check_ui_text.py`（构建前自动通过 38 项对话框文本宽度静态校验） |
| **中文版编译参数 (`CFLAGS`)** | `-Isource -Ibuild/zh -Wf--include=port_types.h -DLANG_ZH`（通过 `-Wf--include=port_types.h` 统一将 `BYTE` 定义为无符号 `unsigned char`） |
| **中文版链接参数 (`LDFLAGS`)** | `-Wm-yo32 -Wm-yc -Wm-yt0x01 -Wm-ys -Wm-yn"EZGB" -Wl-b_CODE=0x600` |
| **ROM 头部硬件标志** | 标题 `$0134="EZGB"` · CGB 标志 **`$0143=0x80`** · SGB 标志 **`$0146=0x03`** · 映射器 **`$0147=0x01`**（MBC1 协议，内核态 FPGA 将 `$2000` 解码为 8-bit 锁存器直寻 32 Banks）· 容量码 **`$0148=0x04`**（`512 KB`）· 常驻代码起点 **`_CODE=0x0600`** |
| **构建完整性门禁** | Makefile 对全部 **58 个 `.o` 目标文件**逐一执行「编译前强制清理旧 `.o` + 编译后校验文件存在且时间戳新于源文件」双重校验，并在链接后扫描 `link.log` 拦截 `spans into the next` 跨 Bank 溢出 |

### 3. 单文件 `512 KB (32 ROM Banks)` 空间分布图与逐区明细

<div align="center">
  <img src="docs/shots/18-rom-32bank-layout.png" alt="单文件 ezgb.dat 32-Bank 空间占用分布图" width="880" />
</div>

<details>
<summary><b>点击展开查看全部 32 个 ROM Bank 精确字节占用明细表（解析自链接产物 <code>build/zh/ezgb_zh.ihx</code>）</b></summary>

<br />

中文彩色版 `ezgb.dat` 共由 **58 个目标模块（`.o`）** 静态链接为 **32 个 16 KB ROM Banks（总大小 `524,288` 字节）**，有效占用 **`496,547` 字节（总填充率 `94.7%`，剩余 `27,741` 字节）**；同步编译的英文对照版 `LANG=en` 由 35 个 `.o` 模块链接为 16 个 ROM Banks（`262,144` 字节）：

| ROM Bank 区间 | 单区容量 / 数量 | 已用字节（填充率） | 剩余字节 | 驻留的核心源码模块与功能职责 |
| :--- | :--- | :--- | :--- | :--- |
| **`Bank 00`** | `16,384` B × 1 | **`14,510` B（`88.6%`）** | `1,874` B | 常驻区（`0x0020–0x3D32`）：中断向量、跨 Bank 调用跳板、`main.c`、`ezgb_hw.c`、`diskio.c`、`drawing.s`、`vram_put.s`、`ui_zh_home.c`（AI 新增常驻 VRAM Bank 切换与高速写入桩） |
| **`Bank 01`** | `16,384` B × 1 | **`13,723` B（`83.8%`）** | `2,661` B | `Bank_fun.c`（游戏装载与 SRAM 存档回写）、`ui_zh_ext.c`（AI 新增中文弹窗与扩展绘制） |
| **`Bank 02`** | `16,384` B × 1 | **`15,613` B（`95.3%`）** | `771` B | **AI 核心渲染区**：`ui_zh.c`（CGB「默认主题」全彩外壳、OAM 精灵与 1px 跑马灯）、`ui_zh_fast.s`（AI 编写 SM83 汇编字模合成核）、`asc12x6.c`、`s4_assets.c`（原创 CGB 图标与调色板）、`SD_operate.c`、`launch.s`、`sgb.s` |
| **`Bank 03`** | `16,384` B × 1 | **`14,318` B（`87.4%`）** | `2,066` B | `ff_3.c`（FatFs 文件系统拆分卷 3） |
| **`Bank 04`** | `16,384` B × 1 | **`10,910` B（`66.6%`）** | `5,474` B | **AI 交互页面区**：`s4_pages.c`（11 项全中文「设置」页与 5 行「系统版本信息」页）、`rommenu.c`（单游戏「菜单」）、`setpage.c`、`list8.c`、`GBcard_OP.c`、`RTC.c` |
| **`Bank 05`** | `16,384` B × 1 | **`14,183` B（`86.6%`）** | `2,201` B | `ff.c`（FatFs 核心卷）+ **`list_zh.c`**（AI 编写中文 8 行离屏渲染与 `17.34 页/秒` 可打断翻页引擎） |
| **`Bank 06–07`** | `16,384` B × 2 | `14,068` B / `14,317` B | `2,316` B / `2,067` B | `ff_1.c`（`85.9%`）、`ff_2.c`（`87.4%`）FatFs 目录与簇链操作分卷 |
| **`Bank 08`** | `16,384` B × 1 | **`16,236` B（`99.1%`）** | `148` B | `browser.c`（目录排序与非游戏文件过滤）、`ezcfg.c`（`console_init` CGB 检测、`cpu_fast()` 双倍速激活与 `/EZGB.CFG` 读写） |
| **`Bank 09`** | `16,384` B × 1 | **`13,449` B（`82.1%`）** | `2,935` B | `ff_4.c`、`ffunicode.c`（FatFs 长文件名编码桥接） |
| **`Bank 10–21`** | `16,384` B × 12 | **`196,608` B（`100.0%`）** | `0` B | `hzk12_0.s`–`hzk12_11.s`：AI 由 `Fusion Pixel 12px`（`SIL OFL-1.1`）栅格化打包的 **7,478 字 `Fusion12` GBK 汉字点阵库**（每区满载 16 KB） |
| **`Bank 22–29`** | `16,384` B × 8 | **`131,072` B（`100.0%`）** | `0` B | `cp936_0.s`–`cp936_7.s`：CP936（GBK ↔ Unicode）双向长文件名转换码表（每区满载 16 KB） |
| **`Bank 30`** | `16,384` B × 1 | **`12,020` B（`73.4%`）** | `4,364` B | `textview.c`（文本查看器）、`plays.c`（星标与游玩次数记录）、`modmisc.c`、`Help.c`、`UI.c` |
| **`Bank 31`** | `16,384` B × 1 | **`15,520` B（`94.7%`）** | `864` B | `sdlist.c`（「文件」列表主循环）、`savemgr.c`（「存档备份管理」中文界面）、`msgbox.c`（中文确认框）、`ff_5.c` |

</details>

## 四、测试环境、社区彩色固件版本与原版固件/黑白机四灰阶专门板块

本内核**主要面向刷写了社区彩色定制固件的 EZ-Flash Junior + Game Boy Color（GBC）彩色掌机开发并测试通过**：

- **上游已公开发布并测试通过的版本**：上游 [lukesau/ezgb](https://github.com/lukesau/ezgb) 官方已公开发布并通过测试的是基于 **`FW5`（`fw5-0918`）的社区固件 Mod**（`fw5-mod`，可通过上游项目的 [在线 Patcher 页面](https://lukesau.github.io/ezgb/patcher/) 或 Release IPS 补丁对官方 `FW5` 升级包打补丁获得）。
- **基于 `FW6` 的社区固件 Mod（需从上游源码编译）**：上游 [lukesau/ezgb](https://github.com/lukesau/ezgb) 仓库主干中也包含了针对 `FW6` 的社区固件 Mod 代码，但**上游目前尚未发布 `FW6` 固件 Mod 的预编译 Release**；本项目在 `FW6` 环境下的彩色模式测试使用的是**根据上游 GitHub 仓库源码自行编译构建的 `FW6` 社区固件 Mod**。
- 上述社区彩色固件均在底层 `stage1` 引导头开启了 CGB 标志（`$0143 = 0x80`），开机后将 GBC 以**原生 CGB 彩色 + `8.38 MHz` 双倍速模式**移交给 `ezgb.dat`，并支持 `512 KB (32 Banks)` 扩容内核加载。

| 主机与烧录卡固件组合 | 能否开机引导 | 界面色彩与运行表现 | 兼容性结论与风险说明 |
| :--- | :--- | :--- | :--- |
| **GBC / GBA + 社区彩色固件 Mod**（上游已发布的 `FW5-mod`，或基于上游 GitHub 源码自行编译的 `FW6` 固件 Mod） | 正常引导 | **原生 CGB 全彩「默认主题」+ `8.38 MHz` 双倍速流畅运行** | **主力目标环境（测试通过）** |
| **GBC / GBA + 官方未改原版 `FW6`**（随官方 `1.06e` 发布） | 可加载 `512 KB` | **锁死在 DMG 四灰阶 + `4.19 MHz` 单倍速兼容模式** | 原版 `stage1` 未置 CGB 标志，失去彩色与双倍速（具体灰阶画面见下方） |
| **GBC / GBA + 官方未改原版 `FW5` 或原版 `FW4`** | **未验证 / `FW4` 可能无法引导** | 即使能进系统也会落入 DMG 四灰阶单倍速模式 | 原厂老引导未针对 32 Banks 作官方验证；若黑屏拷回旧 `ezgb.dat` 即可恢复 |
| **初代 GB（DMG）/ GBP / GBL / SGB 等纯黑白主机** | 视卡带固件而定 | **纯黑白四灰阶 `4.19 MHz` 单倍速，无 VRAM Bank 1** | **不保证显示正常与操作流畅**（详见下方四灰阶专门说明） |
| **非正版克隆卡 / 山寨盗版卡** | 未知 | 未知 | **严禁在克隆卡上刷写任何固件包**；内核文件本身亦不做兼容承诺 |

### 原版 `FW5 / FW6` 固件与初代 GB 黑白机：四灰阶运行画面与兼容性声明

同一份 `ezgb.dat` 在未刷社区彩色固件（落入 DMG 兼容模式）或初代黑白 GB 主机上的真实模拟器运行截取如下：

| ① 原版 `FW5/FW6` 固件 · 「文件」四灰阶 (`BGP=0xE4`) | ② 初代 Game Boy (DMG) · 四阶灰绿液晶表现 | ③ 原版 `FW5/FW6` · 「设置」四灰阶 | ④ 原版 `FW5/FW6` · 单游戏「菜单」四灰阶 |
| :---: | :---: | :---: | :---: |
| <img src="docs/shots/11-gray-files.png" alt="四灰阶文件列表" width="200" /> | <img src="docs/shots/12-dmg-olive-files.png" alt="初代GB灰绿文件列表" width="200" /> | <img src="docs/shots/13-gray-settings.png" alt="四灰阶设置页" width="200" /> | <img src="docs/shots/14-gray-rommenu.png" alt="四灰阶单游戏菜单" width="200" /> |

- **为什么 GBC 插原版 `FW5 / FW6` 固件也会变成四灰阶**：官方原版未改 `FW5 / FW6` 固件内置的 `stage1` 引导头在 `$0143` 处未置 CGB 彩色标志（`0x00`）。GBC 开机运行内置 Boot ROM 时只读取 `stage1` 头部，因而在跳转到 TF 卡上的 `ezgb.dat` 之前，GBC 硬件就已经把 CGB 调色板 RAM、`VRAM Bank 1` 属性层与 `KEY1` 双倍速寄存器全部锁死，强制退化为 DMG 四灰阶单倍速兼容模式。
- **四灰阶模式（`BGP = OBP0 = OBP1 = 0xE4`）的实际视觉表现**：代码中保留了 `!cgb_mode` 基础四灰阶回退，`Fusion12` 中文游戏名、行首 `>` 光标与「开启（纯黑）/ 关闭（深灰）」文字对比仍可辨识；但 **`.gbc` 紫卡带、`.gb` 蓝卡带、黄金文件夹、金色星标以及 `[A] / [B] / SELECT / START` 立体按键全部退化为同一种深灰色阶**，右侧未激活标签的沙色底纹与底部雾青状态栏也全部退化为纯白背景。

> **初代 GB / 黑白机及黑白兼容模式正式免责声明：不保证显示正常，亦不保证运行流畅。**
>
> 本内核的全套 12px/10px 双字号实时像素合成、8 行列表刷新与 `1px` 跑马灯卷轴均按 **CGB `8.38 MHz` 双倍速**算力设计。落入黑白/四灰阶模式后，CPU 被硬件锁定在 **`4.19 MHz` 单倍速（算力直接减半，模拟测试 40 游戏目录连续翻页速率从 CGB 双倍速的 `17.34 页/秒` 降至约 `4.48 页/秒`）**，长文件名跑马灯滚动、大目录刷新与页面切换可能出现明显迟滞或掉帧。若遇到显示异常或旧版原厂固件无法引导，请直接拷回备份的原版 `ezgb.dat`。

## 五、内核特色与原生模拟器运行界面全览

以下 8 张画面全部由本仓库源码编译生成的 `ezgb.dat` 在周期精确 CGB 双倍速（2×）模拟器中搭载开源/自制示例程序 1:1 原生运行直出：

| ① 「文件」主列表（青色 `>` 光标 + 金星标 + 紫/蓝双色卡带） | ② 「最近」游玩页（正圆青时钟联动 + 独立 SRAM Bank 16 缓冲） |
| :---: | :---: |
| <img src="docs/shots/01-files.png" alt="文件列表" width="320" /> | <img src="docs/shots/02-recent.png" alt="最近游玩" width="320" /> |
| **③ 「设置」页（紫色八齿齿轮联动 + 11 项全中文开关）** | **④ 「系统版本信息」页（硬件固件与内核版本独立五行排布）** |
| <img src="docs/shots/03-settings.png" alt="系统设置" width="320" /> | <img src="docs/shots/04-version.png" alt="系统版本信息" width="320" /> |
| **⑤ 单游戏快捷「菜单」（按 `START` 呼出四项中文操作卡）** | **⑥ 「存档备份管理」页（一键备份 / 按日期还原或删除快照）** |
| <img src="docs/shots/05-rommenu.png" alt="单游戏菜单" width="320" /> | <img src="docs/shots/06-savemgr.png" alt="存档备份管理" width="320" /> |
| **⑦ 「时钟校准设置」页（双行居中年月日时分秒 + 反色选位）** | **⑧ 居中模态状态提示框（「正在加载... / 载入中...」）** |
| <img src="docs/shots/07-clock.png" alt="时钟校准设置" width="320" /> | <img src="docs/shots/08-loading.png" alt="正在加载提示框" width="320" /> |

### 核心交互与界面特色拆解

1. **长中文游戏名 `1px` 平滑卷轴滚动（尾字刚好露齐即停驻 `1.0 秒`）**：长中文文件名在光标停留后启动 `s4_scroll_row12()` 微步卷轴，每 2 帧平滑横移 `1px`，当末尾汉字刚好完整显露时立即精准停驻 `1.0 秒` 后自动复位，移动光标即时响应切换：
   <div align="center">
     <img src="docs/shots/17-marquee-3stage.png" alt="原生模拟器连续运行截取的长中文游戏名 1px 卷轴滚动三阶段画面" width="760" />
   </div>
2. **右侧纵向三标签与底部六场景联动状态栏**：右侧固定排布 **`文件`**（黄金文件夹）、**`最近`**（青色正圆时钟）、**`设置`**（紫色八齿齿轮）三标签与森绿 **`SELECT 切换`**、琥珀 **`START 菜单`** 按键标；左下角状态栏在 **`SD卡`** / **`最近`** / **`设置`** / **`菜单`** / **`存档`** / **`时钟`** 六大页面间自动联动切换对应彩色图标与序号（如 `03/08`、`01/11`）。
3. **11 项全中文「设置」与 5 行「系统版本信息」页**：机内直接中文调节 `时钟校准`、`自动存档`、`精简名称`、`开机快启`、`快启游戏`、`次数排序`、`每日备份`、`时钟备份`、`跳过引导`、`SGB边框`、`版本信息`；版本页分行清晰展示 `硬件固件: FWx`、`内核版本: v1.06c`、`界面主题: 默认主题`、`系统字库: Fusion12`、`存储速率: 高速模式 / 兼容半速`。
4. **`17.34 页/秒` 可打断快速翻页与中文模态提示框**：依托 `ui_zh_fast.s` SM83 汇编字模合成核与 WRAM 8 行离屏缓存整屏刷新，CGB 双倍速下按住左右方向键连续翻页达 `17.34 页/秒` 且支持渲染中途按键即时打断；打开大型游戏目录或装载 ROM 时自动居中弹出带立体阴影的「载入中...」与「正在加载...」提示框。

## 六、原来内核已有功能 vs 本定制内核新增特色（22 项全量核对表）

客观划分前人成果与本项目新增特色：下表完整列出官方中文版 `1.06c` 原有能力（6 项）、社区上游 `lukesau/ezgb (mod-1.06)` 新增能力（6 项）以及本定制内核 `ezgb-mod-zhcolor` 新增特色（10 项）：

| # | 功能 / 特色条目 | 来源归属 | 具体实现与对比说明 |
| :-: | :--- | :--- | :--- |
| 01 | 中文长文件名读取与显示 (`CP936` + 12px 汉字) | 官方 `1.06c` 原有 | 官方 `stock-1.06` 中文版（30 Banks）内置 `CP936` 码表与传统 `HZK12` 宋体点阵显示中文文件名 |
| 02 | FAT32 MicroSD 挂载与多级目录浏览 | 官方 `1.06c` 原有 | 基于 ChaN FatFs 驱动卡带 SPI 总线读写 MicroSD 卡目录与文件 |
| 03 | PSRAM 装载与 `MBC1/2/3/5 + RTC` 硬件映射 | 官方 `1.06c` 原有 | 将 `.gb/.gbc` 游戏流式写入板载 PSRAM 并配置 FPGA 硬件 Mapper |
| 04 | 下次开机电池存档回写 (`/SAVER/*.sav`) | 官方 `1.06c` 原有 | 开机自动或提示将卡带电池 SRAM 中的上局游戏存档回写保存至 SD 卡 `/SAVER` 目录 |
| 05 | 最近游玩历史记录 (`RecentlyPlay_gb.txt`) | 官方 `1.06c` 原有 | 记录近期启动过的游戏路径列表 |
| 06 | 硬件 RTC 时间设置与英文版本页 | 官方 `1.06c` 原有 | 原厂 `1.06c` 提供纯英文黑白界面的 `TIME SET` 与 `HELP (ver: FWx K1.06c)` |
| 07 | 完善中文名游戏 `.sav` 存档创建与自动建 `/SAVER` 目录 | 上游 `mod-1.06` 新增 | `lukesau` 兼容无符号字节下的 GBK 双字节中文路径解析，并在缺失时自动创建 `/SAVER` 目录 |
| 08 | 多槽位按日期存档备份 / 还原 / 每日自动备份 | 上游 `mod-1.06` 新增 | 新增 `savemgr.c`（上游为英文界面），支持同一游戏保留多份历史存档快照 |
| 09 | 单游戏快捷菜单与星标置顶 / 游玩次数排序 | 上游 `mod-1.06` 新增 | 新增 `rommenu.c` 与 `plays.c` (`/.ezgbplays`)，支持星标置顶、频次排序与精简文件名标签 |
| 10 | 开机快速直启指定游戏 (`Fast Launch`) | 上游 `mod-1.06` 新增 | 登记指定游戏至 `/EZGB.CFG` 开机直入，按住 `START` 可取消返回菜单 |
| 11 | SD 卡时间戳备份与掉电恢复 (`RTCSD`) | 上游 `mod-1.06` 新增 | 时间戳备份至 SD 卡，卡带纽扣电池耗尽换电后可便捷恢复时间基准 |
| 12 | 跳过引导画面 / SGB 边框包重发 / TXT 查看与 `Bank 0` 解耦 | 上游 `mod-1.06` 新增 | 支持 `$0100` 直接跳转启动、Super Game Boy 边框包重发、英文 TXT 阅读，并释放常驻空间 |
| 13 | **全界面 100% 中文闭环 + 系统字库 `Fusion12` 换代** | **本定制内核特色** | 全套标签、设置、存档管理与弹窗 100% 汉化，换装 `7,478` 字 12px/10px 缝合黑体像素字库 |
| 14 | **CGB 全彩「默认主题」立体外壳与「文件 / 最近 / 设置」三标签** | **本定制内核特色** | 启用 8 BG + 8 OBJ CGB 硬件调色板；右侧纵向排布黄金文件夹、正圆青时钟、紫色八齿齿轮三标签 |
| 15 | **行首青色 `>` 箭头光标 + 紫(`.gbc`)/蓝(`.gb`)卡带 + 金色星标** | **本定制内核特色** | 采用 `6×9` 青色立体 `>` 精灵光标；自动区分 `.gbc`/`.gb` 双色卡带，星标直接替换为金色五角星 |
| 16 | **横置 `12×8`「SD卡」状态图标与底栏六页面联动显示** | **本定制内核特色** | 底部状态栏在「SD卡 / 最近 / 设置 / 菜单 / 存档 / 时钟」六页面间自动切换对应彩色图标与序号 |
| 17 | **红蓝立体 `[A][B]` 与森绿 `SELECT 切换` / 琥珀 `START 菜单` 按键标** | **本定制内核特色** | 右侧与底部操作提示均采用珊瑚红 `[A]`、钢蓝 `[B]`、森绿 `SELECT`、琥珀 `START` 立体彩色按键标 |
| 18 | **五行「系统版本信息」页（固件 / 内核 / 默认主题 / Fusion12 / 速率）** | **本定制内核特色** | 从设置「版本信息」进入，清晰分行展示硬件固件、`v1.06c`、`默认主题`、`Fusion12` 与存储速率 |
| 19 | **`1px` 微步平滑卷轴滚动（尾字刚好露齐即停 `1.0 秒` 复位）** | **本定制内核特色** | 每 2 帧平滑微移 `1px`，滚至末尾汉字刚好完整显露即停驻 `1.0 秒` 后复位重头显示 |
| 20 | **`17.34 页/秒` 可打断快速翻页 +「载入中... / 正在加载...」提示框** | **本定制内核特色** | 按住左右键达 `17.34 页/秒` 连续翻页且按键即时打断；大目录与启动弹出居中中文模态状态框 |
| 21 | **11 项全中文「设置」、单游戏「菜单」与「存档备份管理」界面** | **本定制内核特色** | 将 11 项系统设置、START 四项快捷卡片、多槽位存档备份管理及时钟校准全部重塑为全彩中文页面 |
| 22 | **SM83 汇编字模合成核 (`ui_zh_fast.s`) 与 WRAM 8 行离屏缓存刷显** | **本定制内核特色** | 面向 CGB `8.38 MHz` 双倍速编写汇编点阵合成模块与 8 行离屏整屏刷新管线，配独立 SRAM 最近列表缓冲 |

## 七、快速装卡使用与本地复现编译

### 1. 装卡步骤与二进制校验值

1. 确认掌机为 **GBC（或兼容 CGB 模式的彩色机型）** 且 EZ-Flash Junior 已刷写 **社区彩色定制固件**（上游公开发布的 `FW5-mod`，或基于上游 GitHub 源码编译的 `FW6` 固件 Mod）。
2. 从本仓库 **[Releases](https://github.com/xzy50/ezgb-mod-zhcolor/releases)** 下载 `ezgb-mod-zhcolor-release.zip` 并解压。
3. **备份** TF（microSD，FAT32）卡根目录原有的 `ezgb.dat` 以及整个 `/SAVER` 文件夹到电脑。
4. 将解压得到的 `ezgb.dat`（`524,288` 字节，文件名保持不变）拷入 TF 卡**根目录**覆盖同名文件，插卡开机即可使用（如需回退，拷回备份的旧 `ezgb.dat` 即可）。

| 文件 | 适用语言与界面 | 大小 | SHA-256 | MD5 |
| :--- | :--- | :--- | :--- | :--- |
| `ezgb.dat`（中文主版） | 全中文 + CGB 全彩「默认主题」（`Fusion12`） | `524,288` B (32 Banks) | `3447e9a4a16976b04df96bfeb88f80df4908d60d9b014e5a267ba498eed0e324` | `ffb213b51f31e50480ea238a1e1f3502` |
| `en/ezgb.dat`（英文版） | 上游英文 12px 界面 | `262,144` B (16 Banks) | `c3f2badd02b108a1b2817c84b9fc33fab645522a45b992e652338e9a63d101c5` | `e34901a1b2b1cb384a3877c4907eca51` |

### 2. 本地复现编译与仓库目录结构

依赖 **[GBDK-2020 4.5.0](https://github.com/gbdk-2020/gbdk-2020/releases/tag/4.5.0)**（内置 SDCC 4.5.1 `sm83`）、**GNU Make** 与 **Python 3.8+**：

```sh
# 克隆仓库并一键编译中文彩色版（默认）
git clone https://github.com/xzy50/ezgb-mod-zhcolor.git
cd ezgb-mod-zhcolor
GBDK=/path/to/gbdk ./build.sh

# 同时干净重编中文彩色版 (32 Banks) 与英文版 (16 Banks)
GBDK=/path/to/gbdk ./build.sh --both

# 清理全部中间产物与 release 输出
GBDK=/path/to/gbdk ./build.sh --distclean
```

```text
ezgb-mod-zhcolor/
├── build.sh                   一键构建与哈希校验脚本（支持 --zh / --en / --both / --clean / --distclean）
├── makefile                   GBDK-2020 独立主构建脚本（默认 LANG=zh，含双重 .o 校验与跨 Bank 溢出拦截）
├── VERSION                    内核版本号定义
├── LICENSE-APACHE-2.0         本仓库双重开源许可证之一：Apache License 2.0 原文
├── LICENSE-AGPL-3.0           本仓库双重开源许可证之二：GNU AGPL-3.0 原文
├── NOTICE.md                  代码谱系、双协议授权说明与全部第三方组件署名声明
├── CHANGELOG.md               版本功能特性记录
├── RELEASING.md               GitHub 建仓与 Release 发布维护指南
├── licenses/                  内置第三方组件许可证原文（SIL OFL-1.1 / GPLv2+LE / Tamzen）
├── docs/
│   ├── shots/                 主页内嵌头图、三代谱系图、32-Bank 空间图、CGB 运行图与四灰阶运行图（共 19 张）
│   └── UPSTREAM-mod-1.06-README.md   上游 lukesau/ezgb kernel/mod-1.06 原始技术文档留档
├── source/                    内核全部 C 与 SM83 汇编源码（含 AI 生成的 ui_zh* / s4_* / list_zh 模块及字库分卷）
└── tools/                     AI 编写的像素资产编译器（gen_s4_assets.py）、中文文案表生成器与校验打包脚本
```

## 开源协议与致谢

- **双重开源协议（`Apache-2.0 OR AGPL-3.0`）**：与上游 [lukesau/ezgb (`kernel/mod-1.06`)](https://github.com/lukesau/ezgb) 保持完全一致，本项目（[xzy50/ezgb-mod-zhcolor](https://github.com/xzy50/ezgb-mod-zhcolor)）所有新增与修改代码采用 **[Apache License 2.0](LICENSE-APACHE-2.0)** 或 **[GNU Affero General Public License v3.0 (AGPL-3.0)](LICENSE-AGPL-3.0)** 双重许可发布（`SPDX-License-Identifier: Apache-2.0 OR AGPL-3.0-only`），使用者与下游开发者可**任选其一**适用。
- **内置第三方组件原始许可**：各内置第三方组件保留其原始版权与许可证（[TakWolf/fusion-pixel-font](https://github.com/TakWolf/fusion-pixel-font) 为 `SIL OFL-1.1`，[ChaN FatFs](https://elm-chan.org/fsw/ff/doc/appnote.html) 为单条款 BSD 风格许可，[GBDK-2020](https://github.com/gbdk-2020/gbdk-2020) 运行库与 `source/drawing.s` 为 `GPLv2 + Linking Exception`），完整声明见 **[NOTICE.md](NOTICE.md)** 与 [`licenses/`](licenses/)。
- **致谢**：感谢 **EZ-Flash 官方团队**设计硬件并以 `Apache-2.0` 开放 `1.06` 基础内核源码，感谢 **[Luke Esau (`lukesau/ezgb`)](https://github.com/lukesau/ezgb)** 构建双许可 `kernel/mod-1.06` 与彩色引导固件生态，感谢 **TakWolf**、**ChaN** 以及 **GBDK-2020 / SameBoy** 开源社区。
- **非官方声明与商标归属**：本项目为社区独立非官方开源项目，与 EZ-Flash 官方及任天堂（Nintendo）无任何隶属或授权关系；文中提及的 EZ-Flash、Game Boy、Game Boy Color 等名称均为其各自权利人的商标，仅用于说明软硬件适用范围。软件按“现状”免费提供，作者不对任何存档丢失或硬件异常承担责任，请定期备份 TF 卡存档。
