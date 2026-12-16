#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate source/zh_str.h with pure ASCII hex-escaped GBK string macros."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "source", "zh_str.h")

STRINGS = {
    # 10px Sidebar / Status Bar / Key Hints
    "ZHS_TAB_FILE":     "文件",
    "ZHS_TAB_RECENT":   "最近",
    "ZHS_TAB_SET":      "设置",
    "ZHS_BAR_SD":       "SD卡",
    "ZHS_BAR_PICK":     "选游戏",
    "ZHS_BAR_DOC":      "文档",
    "ZHS_BAR_MENU":     "菜单",
    "ZHS_BAR_SAVE":     "存档",
    "ZHS_BAR_CLOCK":    "时钟",
    "ZHS_KEY_TAB":      "切换",
    "ZHS_KEY_MENU":     "菜单",

    # Unified Button Labels (paired with [A] / [B] keycap badges)
    "ZHS_BTN_OK":       "确定",
    "ZHS_BTN_BACK":     "返回",
    "ZHS_BTN_SAVE":     "保存",
    "ZHS_BTN_CANCEL":   "取消",
    "ZHS_BTN_RESTORE":  "恢复",
    "ZHS_BTN_SKIP":     "跳过",
    "ZHS_BTN_RET_SET":  "返回设置",
    "ZHS_BTN_CONT":     "继续",

    # Star glyph (kept for compatibility if needed)
    "ZHS_STAR":         "★",

    # Empty states & status toasts
    "ZHS_EMPTY_DIR":    "当前目录为空",
    "ZHS_EMPTY_RECENT": "暂无游玩记录",
    "ZHS_READING":      "载入中...",
    "ZHS_LOADING":      "正在加载...",
    "ZHS_RECENT_BUSY":  "更新记录...",
    "ZHS_ERR_FILE":     "文件不支持",
    "ZHS_TOO_MANY1":    "目录文件过多",
    "ZHS_TOO_MANY2":    "仅显示前 416 项",
    "ZHS_BAT_DRY1":     "卡带电池耗尽!",
    "ZHS_BAT_DRY2":     "请更换 CR1220",
    "ZHS_FLAUNCH_TIP1": "开机按住 START",
    "ZHS_FLAUNCH_TIP2": "可取消自动快启",

    # Boot RTC Restore Card
    "ZHS_RTC_TITLE":    "时钟异常恢复",
    "ZHS_RTC_CHIP":     "芯片",
    "ZHS_RTC_SD":       "备份",

    # Boot Save Backup Dialog
    "ZHS_SAV_ASK":      "备份上局存档?",
    "ZHS_SAV_BUSY":     "正在保存...",
    "ZHS_SAV_OK":       "存档保存成功!",
    "ZHS_SAV_ERR1":     "存档写入失败!",
    "ZHS_SAV_ERR2":     "按 B 返回",

    # Settings Tab (11 rows)
    "ZHS_SET_CLOCK":    "时钟校准",
    "ZHS_SET_AUTOSAVE": "自动存档",
    "ZHS_SET_CLEAN":    "精简名称",
    "ZHS_SET_FLAUNCH":  "开机快启",
    "ZHS_SET_FGAME":    "快启游戏",
    "ZHS_SET_PLAYS":    "次数排序",
    "ZHS_SET_DAILY":    "每日备份",
    "ZHS_SET_RTCSD":    "时钟备份",
    "ZHS_SET_SKIPBOOT": "跳过引导",
    "ZHS_SET_SGB":      "SGB边框",
    "ZHS_SET_ABOUT":    "版本信息",

    "ZHS_VAL_ON":       "开启",
    "ZHS_VAL_OFF":      "关闭",
    "ZHS_VAL_AUTO":     "自动",
    "ZHS_VAL_UNSET":    "未设置",
    "ZHS_VAL_AUTO_ROM": "(自动)",
    "ZHS_VAL_LOCKED":   "锁定",

    # Clock Editor & About Card
    "ZHS_CLK_TITLE":    "时钟校准设置",
    "ZHS_CLK_HINT1":    "左右选位 上下调整",
    "ZHS_ABT_TITLE":    "系统版本信息",
    "ZHS_ABT_HW":       "硬件固件: ",
    "ZHS_ABT_KRN":      "内核版本: v1.06c",
    "ZHS_ABT_THEME":    "界面主题: 默认主题",
    "ZHS_ABT_FONT":     "系统字库: Fusion12",
    "ZHS_ABT_SD_FULL":  "存储速率: 高速模式",
    "ZHS_ABT_SD_HALF":  "存储速率: 兼容半速",

    # Game Options Menu (rommenu)
    "ZHS_RM_START":     "开始游戏",
    "ZHS_RM_SAVES":     "存档管理",
    "ZHS_RM_STAR":      "星标置顶",
    "ZHS_RM_UNSTAR":    "取消星标",
    "ZHS_RM_FL_ON":     "开机快启: 开启",
    "ZHS_RM_FL_SET":    "开机快启: 已选",
    "ZHS_RM_FL_OFF":    "开机快启: 关闭",

    # Save Backup Manager (savemgr)
    "ZHS_SM_TITLE":     "存档备份管理",
    "ZHS_SM_BACKUP":    "备份当前存档",
    "ZHS_SM_NOSAVE":    "暂无当前存档",
    "ZHS_SM_RESTORE":   "还原此备份",
    "ZHS_SM_DELETE":    "删除此备份",
    "ZHS_SM_ASK_RES":   "确认还原备份?",
    "ZHS_SM_ASK_DEL":   "确认删除备份?",
    "ZHS_SM_WORK":      "正在读写...",
    "ZHS_SM_DONE":      "操作已完成",
    "ZHS_SM_ERR":       "操作失败!",
}


def to_c_hex(s):
    b = s.encode("gbk")
    return "".join(f"\\x{x:02X}" for x in b)


def main():
    lines = [
        "/* Auto-generated GBK string literals for LANG=zh (pure ASCII source) */",
        "#ifndef ZH_STR_H",
        "#define ZH_STR_H",
        "",
    ]
    for k, v in STRINGS.items():
        lines.append(f'#define {k:20s} "{to_c_hex(v)}"  /* {v} */')
    lines.extend(["", "#endif /* ZH_STR_H */", ""])
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    print(f"Wrote {OUT} ({len(STRINGS)} GBK string macros).")


if __name__ == "__main__":
    main()
