# Changelog

## Unreleased

- L 能力菜单（`ShortCutMainItem_00`，能力轮盘）按游戏内菜单处理：A 使用 `[menu]` 映射，不跳跃。
  D-pad 快捷选择条（`ShortCut_00`）、Autobuild 列表和 Purah Pad 相机仍保持普通游戏语义。

## v0.1.0 — 2026-12-16

首个公开版本，目标游戏 1.4.3、TOTKRecomp v0.5.3。

- 普通游戏中把 Xbox A 变成游戏的跳跃动作，菜单中 A 保持确认；B/X/Y 默认保持游戏原生映射。
- 读取游戏存档 `save:/option.sav` 中的 **Swap Jump Controls**，支持游戏内开/关两种状态；切换后从菜单返回即生效。
- 通过 `romfs/xac.ini` 配置普通游戏和菜单的四个面板键（`jump` / `run` / `attack` / `confirm` / `cancel` /
  `mirror` / `none` / 固定 `switch_*`）。修改配置后重启游戏即可，不需要重新构建插件。
- 移除了旧模板的静态符号表，插件改为动态导入；修复了 init 阶段的 `malloc` 地址错误。
- 使用 `--gc-sections` 精简插件；支持 `save:` 和 `content:`（RomFS）文件读取。

### 验证状态

- Steam Deck（TotK 1.4.3 / TOTKRecomp 0.5.3+63570a36）上插件 service run 通过（2 hooks）。
- 运行日志确认 `xac: keymap loaded`、游戏内 Swap Jump Controls 读取和菜单/游戏上下文切换。
- 游戏内 T01–T16 的人工按键验收尚待补完，详见 `VERIFICATION.md`。
