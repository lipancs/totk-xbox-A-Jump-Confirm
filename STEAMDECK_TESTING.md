# Steam Deck / SteamOS 验证步骤

本文件给 Steam Deck 上以游戏内测试为主的验证路径使用。需要 **TOTK 1.4.3** 和 **TOTKRecomp v0.5.3**；
v0.5.2 的插件加载与 1.4.3 偏移相同但未实机验证，若在 v0.5.2 上测试请注明。Windows 版通过 Proton 运行和原生
Linux 版都适用，区别只在 `mods` 文件夹的位置。

## 1. 安装

1. 解压 `Xbox-A-Jump-Confirm.zip`，得到 `Xbox A Jump Confirm/` 文件夹。
2. 把它放到 TOTKRecomp 的 `mods` 文件夹下，最终结构必须是：

   ```text
   mods/
   └── Xbox A Jump Confirm/
       ├── exefs/
       │   └── subsdk9
       └── romfs/
           └── xac.ini
   ```

   推荐从游戏内的 **F1 → Mods → Open mods folder** 打开该目录，避免放错位置。

   - Windows 版（Steam Deck 上用 Proton）：`mods` 在 `totk.exe` 旁边，通常在 Steam 库的游戏目录或
     `compatdata` 前缀内。
   - 原生 Linux 版：`mods` 在 `totk` 可执行文件旁边。

3. 不要复制 `main.npdm`；TOTKRecomp 使用自己的共享 `main.npdm`。
4. 首次加入代码插件后启动游戏，TOTKRecomp 会重建一次（可能先关闭再打开重建窗口）。等待重建完成。
5. 在 **Mods** 页面启用 `Xbox A Jump Confirm`，重启游戏。
6. 调整键位时只编辑 `mods/Xbox A Jump Confirm/romfs/xac.ini`，退出并重启游戏即可，不需要重新构建插件。
   语法和示例见 [README.md](README.md) 的“键位配置”一节。游戏内的 Swap Jump Controls 可以不改文件、直接在
   Options 里切换，返回普通游戏时生效。

如果 Mods 页面显示插件无法运行（例如 `Its plugin ... cannot run in the port`），**不要强制启用**。把该行完整文字和
`logs/totk.log` 中相关的 `mods:` / `plugins:` 行发给开发者。

## 2. 先看日志

在游戏设置菜单的 **Advanced** 页面使用 **Open log folder**，或直接找 `totk.exe` / `totk` 旁边的
`logs/totk.log`。正常时应看到：

```text
xac: Xbox A Jump Confirm init
xac: full-key GetNpadStates hooked
xac: handheld GetNpadStates hooked
xac: keymap loaded
```

如果只看到其中一个 `hooked`，仍可测试；至少一个被 hook 即表示插件已生效。

运行时每次上下文变化还会输出：

```text
xac: context menu
xac: context gameplay
```

这两行可以直接用来判断插件有没有把某个界面识别为菜单；如果实际行为与日志里的上下文不一致，把日志一起回传。

如果看到下面的行，说明启动时读到了游戏内的 Swap Jump Controls：

```text
xac: game Swap Jump Controls on
xac: game Swap Jump Controls off
```

如果看到 `xac: cannot read content:/xac.ini`，检查 `romfs/xac.ini` 是否放到了正确位置；看到
`xac: keymap has invalid entries` 说明配置里有非法项，插件会使用能识别的项和默认值。

如果看到：

```text
xac: game is not 1.4.3; idle
```

说明游戏不是 1.4.3。

如果菜单行为不对，可临时调试：

- 在 `totk.ini` 的 `[mods]` 段写 `plugin_trace = 1`，日志会记录插件 hook entry 的首次调用；
- 设置环境变量 `TOTK_MENU_CURSOR_LOG=1`（或在启动选项里加 `TOTK_MENU_CURSOR_LOG=1 %command%`），
  日志会列出 TOTKRecomp 读到的游戏 UI 屏幕名称，便于对照本插件用的同一组 `ScreenMgr` 偏移。

## 3. 建议测试顺序

先在普通游戏世界里（不是标题画面）确认 A、B、X、Y，然后逐个打开菜单。完整清单见 README 的 T01–T18。

### 普通游戏（默认键位，Swap Jump Controls 关闭）

| 操作 | 预期 |
|---|---|
| 短按 Xbox A | 只跳跃 |
| 长按 Xbox A | 不触发确认 |
| 按 Xbox X | 跳跃（v0.5.3 `pad_layout=xbox` 的实际行为） |
| 按 Xbox Y | 攻击（保持不变） |
| 按 Xbox B | 奔跑（保持不变） |

然后在 Options → Controls 打开 **Swap Jump Controls**，返回普通游戏，再按 A：应当仍然跳跃。此时默认配置会让
A 跟随游戏当前跳跃键（Switch B），B 变为跳跃、X 变为奔跑；如果希望 B 永远奔跑、X 永远跳跃，在 `romfs/xac.ini`
的 `[gameplay]` 里写 `b = run`、`x = jump`，然后退出并重启游戏（不需要重新构建）。

### 游戏内菜单

从普通游戏打开背包（`+` / Xbox Menu），用左摇杆或方向键移动焦点；另外按住 L 打开能力菜单（能力轮盘）测试 T17。
游戏原生的能力操作是 A=使用/确认、B=取消；插件在能力轮盘和技能状态中直接使用 `[menu]` 映射，不交换 A/B。能力轮盘
日志应为 `xac: context ability menu`，使用能力的技能状态日志应为 `xac: context ability mode`：

| 场景 | 预期 |
|---|---|
| 背包 | A 确认/选择，不跳跃 |
| 装备界面 | A 确认/装备，不跳跃 |
| 地图 | A 执行地图当前焦点的确认操作，不跳跃 |
| 商店 | A 确认/购买选择，不跳跃 |
| 对话选择 | A 选择当前选项 |
| 关闭菜单时按住 A | 不产生额外跳跃，也不重复确认 |
| F1 设置菜单 | 不经过本 MOD 的菜单判定，游戏收不到输入 |
| L 能力菜单（能力轮盘） | 按游戏内菜单处理（不交换 A/B）：Xbox A = 确认/选择（Switch A）、B = 取消（Switch B），A 不跳跃 |
| 能力技能状态（如通天术） | 日志 `xac: context ability mode`；Xbox A = 使用/确认（Switch A）、B = 取消（Switch B），A 不跳跃；退出回 gameplay |
| D-pad 快捷选择条 / Autobuild / Purah Pad 相机 | 保持普通游戏语义，不被当成菜单 |
| 读档/存档界面、标题菜单 | A 确认/选择，不跳跃 |
| 读取或剧情事件的淡入淡出期间 | 不产生额外跳跃；淡出结束后按住 A 也不应触发动作 |

关闭菜单时按住 A 可以这样测：在菜单里按住 A 不放，同时用 B 关闭菜单，或在焦点处用一个会关闭菜单的确认操作；
重点观察菜单消失后是否出现额外跳跃或确认。

### 键盘（已知限制）

- 普通游戏中：Space 是跳跃；**E 也变成跳跃**（因为 ExeFS 插件看不到输入来源，这是已知限制）。
- 菜单中：E 保持确认。
- 如条件允许，接一个 USB 键盘或蓝牙键盘测 T12；没有外接键盘时在 Desktop Mode 用屏幕键盘也可以。

### 自定义键位

1. 退出游戏，编辑 `mods/Xbox A Jump Confirm/romfs/xac.ini`；
2. 例如把 `[gameplay]` 改成 `a = jump`、`b = run`、`x = jump`、`y = mirror`；
3. 重新启动游戏，不需要重新构建；日志应有 `xac: keymap loaded`；
4. 测试 A/X 跳跃、B 奔跑、Y 攻击；
5. 将文件改回默认值并重启即可恢复默认行为。

请只在游戏退出时编辑 `romfs/xac.ini`。TOTKRecomp 会在启动时校验 RomFS overlay 的文件身份；游戏运行时修改该文件
可能使下一次读取失败或要求重启。

### 启用/停用

在 Mods 页面关闭 `Xbox A Jump Confirm`，重启后确认恢复 TOTKRecomp 原有行为；再启用并重启。注意：代码插件的
首次加入和移除可能触发重建。

## 4. 需要回传

1. `logs/totk.log` 全文（至少包含 `mods:`、`plugins:`、`xac:` 行）。
2. Mods 页面中 `Xbox A Jump Confirm` 那一行的完整文字（截图也可以）。
3. TOTKRecomp 版本、游戏版本、SteamOS/Proton 或原生 Linux。
4. T01–T18 的通过/失败结果；失败时写清是哪个菜单、按了什么、实际发生了什么。
5. 如果游戏崩溃或插件被拒绝：崩溃报告、拒绝原因和附近日志行。

只有这些结果确认后，当前测试构建才能标记为已验证并完成验收。
