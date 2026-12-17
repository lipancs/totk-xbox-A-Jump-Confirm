# Changelog

## v0.1.2 — 2026-12-17

- Add an English README (`README.en.md`) with language links in both READMEs.
- Translate the comments in `romfs/xac.ini` to English; the default key mapping is unchanged.
- Include `README.en.md` in the release ZIP. The plugin binary is unchanged from v0.1.1
  (17,207 bytes, SHA-256 `6ffbb6b2d208bc4cbfa0263cef1e6e6d02f49fffda53c47a416b6c8008df3995`).

## v0.1.1 — 2026-12-17

- L 能力菜单（`ShortCutMainItem_00`，能力轮盘）按游戏内菜单处理，使用 `[menu]` 映射（A=confirm→Switch A，
  B=mirror→Switch B），不交换 A/B；新增 `xac: context ability menu` 日志。
- 使用能力（如通天术）时通过玩家动作状态 `VERB_USE_SPECIAL_POWER` 识别为 `xac: context ability mode`，不再混同
  普通游戏；同样按 `[menu]` 映射处理（Xbox A = 使用/确认，B = 取消），不交换 A/B。
- 修复早先能力上下文错误交换 A/B 的问题；该问题会让所有技能 A 取消/B 确认。
  D-pad 快捷选择条（`ShortCut_00`）、Autobuild 列表和 Purah Pad 相机仍保持普通游戏语义。

### 验证状态

- Steam Deck（TotK 1.4.3 / TOTKRecomp 0.5.3+63570a36）上插件 service run 通过（2 hooks），启动日志确认键位配置、
  游戏内 Swap Jump Controls、能力菜单和技能状态识别。
- T01–T18 的逐项人工验收记录见 `VERIFICATION.md`。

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
