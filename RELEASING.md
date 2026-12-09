# GitHub 建仓与发布维护指南 (`RELEASING`)

## 1. 首次推送到 GitHub (`xzy50/ezgb-mod-zhcolor`)

1. 在 GitHub 上点击右上角 **New repository**，仓库名填 **`ezgb-mod-zhcolor`**，选择 **Public**（**不要**勾选自动生成 `README` / `.gitignore` / `license`）。
2. 解压 `ezgb-mod-zhcolor-github-src.zip` 后进入 `ezgb-mod-zhcolor` 文件夹，直接执行：

```sh
cd ezgb-mod-zhcolor
git init -b main
git add -A
git commit -m "feat: initial release of ezgb-mod-zhcolor (Apache-2.0 OR AGPL-3.0)"
git remote add origin https://github.com/xzy50/ezgb-mod-zhcolor.git
git push -u origin main
```

根目录下的 `README.md` 会直接作为 GitHub 仓库首页的全图文项目简介自动渲染（无需跳转任何外部网站），`LICENSE-APACHE-2.0` 与 `LICENSE-AGPL-3.0` 也会被 GitHub 自动识别并并列展示为双协议标签页。

## 2. 发布前本地干净重编与校验

使用 **GBDK-2020 `4.5.0`**（`SDCC 4.5.1 sm83`）从 `distclean` 状态完整重编并复核校验和：

```sh
GBDK=/path/to/gbdk ./build.sh --distclean
GBDK=/path/to/gbdk ./build.sh --both
```

确认输出：
- `release/zh/ezgb.dat`：`524288` 字节（`32 × 16384`），SHA-256 为 `947b5056f7030db247aea2ad165db414e78b6020c9cf8a52dab65e0ea0a5d669`；
- `release/en/ezgb.dat`：`262144` 字节（`16 × 16384`），SHA-256 为 `a72fc9440b0fb0b0ee5192d9986c4157b48a6178e17a6cdce11a1071ccb55a96`。

## 3. 上传 GitHub Release

打 Tag 并将二进制发布包 `ezgb-mod-zhcolor-release.zip` 上传为 GitHub Releases 附件：

```sh
git tag -a v1.06c-zh -m "EZ-Flash Jr 中文彩色定制内核 (ezgb-mod-zhcolor by xzy50)"
git push origin main --tags
```

**Release 页面说明请务必同时保留以下两条重要提示**：
1. **防刷机声明**：请勿使用本项目更新烧录卡固件，如有损坏概不负责；本包仅含 TF 卡根目录下的内核文件 `ezgb.dat`，替换前请备份原 `ezgb.dat` 与 `/SAVER` 存档目录。
2. **固件与黑白机灰阶兼容性提示**：本内核主要面向刷写了社区彩色定制固件（上游公开发布测试通过的 `lukesau/ezgb` `FW5-mod`，或根据上游 GitHub 仓库源码自行编译的 `FW6` 固件 Mod）的 GBC 测试通过；在初代 GB / GBP 等黑白机或官方原版未改 `FW5 / FW6` 固件落入的 DMG 四灰阶单倍速兼容模式下，图标与标签失去色彩区分且算力减半，不保证界面显示正常及操作流畅度。
