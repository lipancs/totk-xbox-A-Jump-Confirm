# 验证记录

日期：2026-12-16

## 结论

- 源码、主机侧核心测试和 Switch 插件构建已完成。
- 首轮 Steam Deck service run 中旧构建的插件 init 崩溃；已定位根因（残留的旧版静态符号表）并修复。
- 9,626 字节构建已通过 Steam Deck 上的插件 service run（2 hooks）；运行日志确认钩子已接管，并且上下文检测在
  gameplay ↔ menu 间切换。
- 16,337 字节构建的 `save:/option.sav` 的 Swap Jump Controls 读取和 `romfs/xac.ini` 可配置键位已通过
  Steam Deck 上的 service run（2 hooks）、运行时配置/选项读取确认。
- 16,369/16,708/17,556 构建先后加入 L 能力菜单识别、`xac: context ability menu` 日志、`VERB_USE_SPECIAL_POWER`
  技能状态识别和 `xac: context ability mode` 日志；Steam Deck service run 通过，运行日志确认两种能力上下文。
- 但 16,708/17,556 在能力上下文错误地交换了 A/B；用户实测**所有技能异常**。确认 TOTK 原生能力操作是
  **A=使用/确认、B=取消**，交换会把所有技能变成 A 取消/B 确认。
- 当前 17,207 字节构建移除能力轮盘/技能状态的 A/B 交换，二者直接使用 `[menu]` 映射（默认 A→Switch A、B→Switch B）；
  保留 `AbilityState` 检测和 `context ability menu` / `context ability mode` 日志。主机侧测试和静态检查已通过；
  已部署到 Steam Deck，service run 通过（2 hooks），启动日志确认插件、键位配置和游戏设置读取；用户确认提交该版。
- **游戏内 T01–T18 按键行为仍待人工复测**。
- `release/Xbox-A-Jump-Confirm.zip` 是当前构建（17,207）的发布包；已通过 Steam Deck service run，游戏内 T01–T18
  的逐项按键验收记录见本文件。

## 基线

| 项目 | 值 |
|---|---|
| TOTKRecomp | v0.5.3 Stable，tag `63570a3654baacaaf386d0addeea3e9755f6954a` |
| 参考源码 | 默认分支 `386de5197938bc5a3ffb706262a988f7f689a857`；`runtime/input.c`、`runtime/input_map.c`、`runtime/menu_cursor.c`、`runtime/ov_input.c`、`docs/*`、插件工具在该提交与 v0.5.3 tag 完全一致 |
| 游戏 | The Legend of Zelda: Tears of the Kingdom 1.4.3 |
| 布局 | `pad_layout = xbox`（Xbox X = Switch X 跳跃，Xbox Y = Switch Y 攻击） |

### 实际验证机

- SteamOS 原生 Linux 版、Steam Deck。
- 游戏目录的 `totk` 日志显示：`TotK Recomp 0.5.3+63570a36, game 1.4.3`。
- 插件路径：`mods/Xbox A Jump Confirm/exefs/subsdk9`。
- 已通过 SSH 读取重建日志、插件 service run 的 `run.log` 和游戏 `logs/totk.log`。

## 2026-12-16：首轮 service run 崩溃与修复

### 崩溃现象

旧测试构建（`subsdk9` 23,827 字节，SHA-256
`7c9ac4fc93efb688e209f7b21690596092cb8708e5adb84c205f0d36e9ea8cc9`）在 Steam Deck 上重建成功，
但插件被 TOTKRecomp 拒绝，Mods 页面显示：

```text
its init crashed the service run: access violation (0xb) at host 0x5cfc34d
(totk+0x5afc34d), reading address 0x28
```

`run.log` 给出：

```text
FATAL: access violation (0xb) at host 0x5cfc34d (totk+0x5afc34d), reading address 0x28
  in lifted function f_7001495b20 = main+0x1495b20, host +0x8d into it
  ...
  guest frame 0: main+0x14d0f5c
  guest frame 1: plugin0+0x7e70
  guest frame 2: plugin0+0x6128
```

调用链为 `exl_module_init` → `exl_init` → 插件代码 → `main+0x14d0f50`，最终在 `main+0x1495b20` 读取地址 `0x28`。

### 根因

旧构建沿用了 `totk-exlaunch` 模板的静态符号表 `syms/main.sym`，它是 **1.2.1/旧 Switch 布局**的地址：

- 插件的链接脚本设置 `__main_start = . - 0x04dd6000`。
- TOTKRecomp 的本机布局把 `plugin0` 放在 `0x7005200000`，因此 `__main_start = 0x700042a000`。
- `syms/main.sym` 中 `malloc = __main_start + 0x10a6f50`，解析为 `0x70014d0f50`，即 `main+0x14d0f50`。
- 实际 1.4.3 `main` 的 `malloc` 在 `main+0x10b51d0`（由游戏的 `main` NSO 导出表确认）。
- `exl_init` 的 `InitPatcherImpl`/`RwPages`/`virtmem` 路径在 init 中调用 `malloc`，于是跳进了错误的主程序代码并崩溃。

这不是菜单判定或 GOT hook 的问题，崩溃发生在插件 init 的 exlaunch 初始化阶段，尚未走到 `exl_main`。

### 修复

1. 删除模板的 `syms/` 绝对符号表，链接不再加 `-T syms.ld`；所有 libc/系统函数都通过动态导入由
   TOTKRecomp 的 loader 解析到当前游戏版本的正确实现。
2. `exl_init` 只调用 `InitMemLayout()`；不再调用 `virtmemSetup()` 和 `InitPatcherImpl()`。本 MOD 只做 GOT
   数据重定向，不需要 inline hook 或代码 patcher。
3. 链接启用 `--gc-sections`，移除未使用的 exlaunch hook/rtld/patcher 代码。
4. 重新构建后的插件不再导入 `malloc`/`free`；导入项只剩 `strcmp`、`strlen`、`nn::oe::GetDisplayVersion`、
   两个 `nn::hid::GetNpadStates` 和两个未使用的 `nn::ro` 数据符号。插件体积从 23,827 字节降到 9,626 字节。

### 修复前的进一步验证

- 使用实际的 `main` NSO 重新运行 `FindJumpSlot` 的主机侧测试，找到：
  - `_ZN2nn3hid13GetNpadStatesEPNS0_16NpadFullKeyStateEiRKj` 的 `JUMP_SLOT`：`main+0x398b598`
  - `_ZN2nn3hid13GetNpadStatesEPNS0_17NpadHandheldStateEiRKj` 的 `JUMP_SLOT`：`main+0x398b5b0`
- 使用实际游戏 `main` 的导入表运行 TOTKRecomp v0.5.3 的 `check_record`/`reach_check` 合成检查：
  - 两个 GOT 数据写被识别为 data hook，目标为 `plugin0+0x5130` 和 `plugin0+0x5210`；
  - 包装函数可达代码只引用两个 `GetNpadStates`（由游戏 main 导入，允许）。
- 这些是静态/主机侧检查，不能替代修复构建的真实 service run。

## 2026-12-16 复测：service run 通过

修复后的 `subsdk9`（9,626 字节，SHA-256
`4d4c21a2c8d08ba8b2d49a9da757df01d71959097d696562a20028836710e6e4`）在 Steam Deck 上重建后的结果：

- `build-cache/plugins.status`：

  ```text
  D3B88643	3114F5A5	plugin	-	plugin0, 2 hooks
  ```

- 插件 service run（`run.log`）：

  ```text
  [host] plugin-init: ENTER plugin0 DT_INIT at 0x7005204010 (2 init_array entries)
  xac: Xbox A Jump Confirm init
  xac: full-key GetNpadStates hooked
  xac: handheld GetNpadStates hooked
  [host] plugin-init: plugin0 DT_INIT returned
  ```

- `lift-exefs_plugins.log`：
  - run1 / run2 均 exit 0，0 differences；
  - `data main+0x398b598 0x200024b0 -> 0x05205130 (points at plugin0+0x5130)`
  - `data main+0x398b5b0 0x200024e0 -> 0x05205210 (points at plugin0+0x5210)`
  - `plugin0: accepted, 2 hooks`
  - init 的 imports 只有 `_ZN2nn2oe17GetDisplayVersionEPNS0_14DisplayVersionE x1`，没有 `malloc`/`free`。
- 游戏运行日志：

  ```text
  [host] mods: Xbox A Jump Confirm: on, subsdk, ok
  [host] plugins: plugin0: init ran, 2 hooks on (set mod_d3b88643)
  xac: context gameplay
  xac: context menu
  ```

  后续日志还出现 `menu_cursor: screen Title_00`。这证明插件被加载、GOT 改写生效、包装函数在运行时被调用，
  且上下文判定能够从普通游戏切到菜单/标题。

**未完成：** 需要在实机上逐项确认 A 在游戏中的跳跃、菜单中的确认、X/Y/B 保持原行为，以及 T08 的切换边界和
T11 F11/F1 设置菜单、T12 键盘、T13 特殊 UI 等行为。

## 2026-12-16 当前构建：Swap Jump Controls 与可配置键位

当前 `subsdk9` 为 16,337 字节，SHA-256
`e96c52f04d4e7d24781323460e0284cc82a41505243e060cdebaec85eed6f65c`；随包的 `romfs/xac.ini` 是
`cdc8d2c9766ad4b798578ced0e1d054276991d12a6eb32633fb5ede00551772f`。

### 游戏内 Swap Jump Controls

- 游戏存档 `save:/option.sav` 中，**Swap Jump Controls** 是 key `0xef35e764`，键位于文件偏移 `0x30`、
  布尔值位于 `0x34`。在 Steam Deck 上把该选项从 OFF 改成 ON 后，`option.sav` 只在该字节从 0 变成 1，
  并且 TOTKRecomp 生成了对应的旧文件备份（OFF 文件 SHA-256 `492cdca3...`，ON 文件 `cf7dfe41...`）。
- 插件身份检查仍先调用 `nn::oe::GetDisplayVersion`，只允许 1.4.3。
- 插件在第一次读取手柄时以及每次从 TOTK 菜单返回普通游戏时，通过 `nn::fs` 读取 `save:/option.sav`：
  - OFF：语义动作 `jump` 映射为 Switch X，`run` 映射为 Switch B；
  - ON：语义动作 `jump` 映射为 Switch B，`run` 映射为 Switch X。
- 默认键位为 `a = jump`、`b/x/y = mirror`，所以 OFF 时 A/X 都跳、B 奔跑；ON 时 A/B 都跳、X 奔跑、Y 攻击。
  这里尊重游戏自身的设置。

### 可配置键位（`romfs/xac.ini`）

- 随包新增 `romfs/xac.ini`，在游戏内挂载为 `content:/xac.ini`；玩家可配置普通游戏和菜单中每个 Xbox 面板键
  （A/B/X/Y）的动作：`jump`、`run`、`attack`、`confirm`、`cancel`、`mirror`、`none`、固定 `switch_a/b/x/y`。
- 默认配置与原行为一致；修改文件后退出并重启游戏即可，不需要重新构建插件。TOTKRecomp 会在启动时校验
  RomFS overlay 文件身份，因此配置文件在启动后只读取一次；游戏运行时修改它不被支持（需要重启）。
- 游戏内 Swap Jump Controls 是另一项独立值：切换到它并返回普通游戏即重新读取，不需要重启。
- `InputRemapper` 已通用化为四键映射；某个按住的面板键在上下文切换或目标映射变化时，只有目标改变才抑制到松开；
  例如默认的 A 在菜单确认与游戏跳跃之间仍保持原有的切换抑制。
- 新增主机侧测试：配置解析（默认值、section、flat key、非法行、大小写）、自定义映射的 `jump`/`run`/`mirror`/
  `none`/固定键行为、跨上下文按住抑制，以及 `option.sav` 解析。
- 插件新增 `nn::fs` 的只读导入（`OpenFile`、`ReadFile`、`CloseFile`），均在 TOTKRecomp 的 `HOST_FS` 允许列表内；
  `memset`/`strcmp`/`strlen` 等剩余导入在 `SAFE_LIBC` 内。静态 `check_record`/`reach_check` 合成检查通过，
  新的包装函数地址为 `plugin0+0x6fa0` 和 `plugin0+0x7000`。

### 16,267 字节中间构建的路径修正

16,267 字节构建在 Steam Deck 上完成了 service run（2 hooks 被接受），并实际启动游戏：

- `mods: Xbox A Jump Confirm: on, romfs subsdk, ok`，`1 files served (... 1 added)`；
- `xac: game Swap Jump Controls on` 和 `xac: context gameplay` 出现，说明 `save:/option.sav` 读取正常；
- 但 `fs: open failed rom:/xac.ini: 0x202`，原因是 TOTK 实际的 RomFS 挂载名是 **`content:`**
  （日志 `fs mount content: -> RomFS`），不是 `rom:`。因此插件回退到默认键位。
- 当前 16,337 字节构建把配置路径改为 `content:/xac.ini`，并保留 `rom:/xac.ini` / `romfs:/xac.ini` 作为回退；
  同时把静态检查、主机测试和安装包重新更新。

**运行时确认（16,337）：** 重启后的 service run 通过，`plugin0` 2 hooks 被接受；实际游戏日志确认
`mods: Xbox A Jump Confirm: on, romfs subsdk, ok`、`1 files served (... 1 added)`、`xac: keymap loaded`、
`xac: game Swap Jump Controls on` 以及 `context gameplay` → `context menu` 切换。配置与游戏选项读取均正常；
按键行为（T01–T18）仍待人工确认。

## 2026-12-17 能力菜单（`ShortCutMainItem_00`）与能力技能状态

### 17,207 字节构建：移除能力状态的 A/B 交换（当前）

当前 `subsdk9` 为 17,207 字节，SHA-256
`6ffbb6b2d208bc4cbfa0263cef1e6e6d02f49fffda53c47a416b6c8008df3995`；包装函数地址为 `0x72c0`/`0x7320`。

- 17,556 构建已部署到 Steam Deck，service run 通过；运行日志确认 `xac: context ability menu` 和
  `xac: context ability mode`，各能力状态与普通 `gameplay` 可以区分。
- 但用户实测所有技能异常：17,556 在能力上下文交换 A/B，导致 Xbox A 变成取消、B 变成使用/确认。TOTK 原生的
  能力操作是 **A=使用/确认（Switch A）、B=取消（Switch B）**；此前把“能力模式 A 取消/B 确认”当成目标状态是误判。
- 修正：`InputRemapper` 移除 A/B 交换和动作令牌比较，恢复为“映射目标位变化即抑制”；能力轮盘与能力技能状态都只把
  `menu=true` 传给 `InputRemapper`，使用普通 `[menu]` 映射（默认 `a=confirm` → Switch A、`b=mirror` → Switch B）。
- 保留 `AbilityState`（`VERB_USE_SPECIAL_POWER` = 61）检测和 `xac: context ability menu` /
  `xac: context ability mode` 日志；退出能力后回到 `xac: context gameplay`。
- 主机侧测试更新：能力上下文 A→Switch A、B→Switch B（不交换）；从游戏跳跃进入能力上下文时按住 A 被抑制，
  松开后再按 A 为 Switch A；`TestAbilityState` 保留。全部测试通过；静态 `check_record`/`reach_check` 通过。
- 17,207 已部署到 Steam Deck，重建后的 service run 通过（2 hooks），启动日志确认 `xac: keymap loaded`、
  `xac: game Swap Jump Controls on`、`xac: context gameplay` / `xac: context menu`；用户确认提交该版。
  T01–T18 的逐项人工记录仍见本文末尾清单。

### 17,556 字节构建：使用能力时识别为 ability mode（A/B 交换已在 17,207 移除）

17,556 字节构建的 `subsdk9` SHA-256 为
`d697860ba54419b655bf9654babbd73212431ab5036645f6ca24d2b86e4eac68`；包装函数地址为 `0x74b0`/`0x7510`。
该构建已部署到 Steam Deck，service run 通过（2 hooks），运行日志确认 `xac: context ability mode`。

- 16,708 构建已部署到 Steam Deck，service run 通过；运行日志确认 `xac: context ability menu`。
- 用户实测：选择通天术后松开 L 进入通天术技能状态，日志显示 `xac: context gameplay`，而该状态实际有独立的
  A/B 操作。用远程内存读确认此时玩家动作槽为 `VERB_USE_SPECIAL_POWER`（61），且它不等于普通游戏。
- `AbilityState` 按 TOTKRecomp 的 1.4.3 玩家状态链读取：主模块槽位 `main+0x3969918` → root → link/unit →
  proc（状态 7..11 视为删除）→ 组件 `+0x228` → 动作状态 `+0x158` → 5 个动作槽（`+0x1f0`，verb `+0x28`，
  `VERB_INVALID` 284 时读 `+0x4c`）；任一槽为 61 即认定正在使用能力。所有对象指针和 vtable 都做校验。
- 该构建把该状态映射为 `xac: context ability mode`，但同时也错误地交换了 A/B；17,207 已移除交换并保留状态识别与日志。
- 主机侧 `TestAbilityState`：正常值 61、`VERB_INVALID` 回退、proc 状态 7..11 删除态、id 不匹配、空 root/main 等
  边界均测试通过。

### 16,708 字节构建：曾加入能力菜单 A/B 交换（17,207 已移除）

16,708 字节构建的 `subsdk9` SHA-256 为
`4f58b286d535489723d91bd72f65db1c44b565fc92e480978354e04648ff03b5`；包装函数地址为 `0x70b0`/`0x7110`。
该构建已部署到 Steam Deck，service run 通过（2 hooks），运行日志出现 `xac: context ability menu`。

- 16,369 构建已部署（service run 2 hooks 通过）；当时据此误判为能力上下文需要交换 A/B，理由是用户描述能力技能状态
  为 A 取消/B 确认。后续实测表明这是误判：TOTK 原生能力操作就是 A 使用/确认、B 取消。
- 该构建在 `[menu]` 映射后交换最终 Switch A/B 位：Xbox A 输出 Switch B、Xbox B 输出 Switch A；17,207 已移除。
- 抑制逻辑同时比较每个按键的 `KeyAction` 令牌：即使上下文切换前后的最终目标位相同（例如 Swap Jump Controls ON 时
  游戏 A 跳跃与能力菜单 A 确认都输出 Switch B），按住 A 进入能力菜单也会被抑制直到松开。
- 新增日志 `xac: context ability menu`（能力菜单打开期间），与普通 `xac: context menu` 和 `xac: context gameplay` 区分。
- 主机侧当时新增过 A/B 交换测试；17,207 已改为 A→Switch A、B→Switch B（不交换）并保留按住抑制。静态检查通过；
  Steam Deck service run 已通过。

### 16,369 字节构建：能力菜单纳入 menu 处理

16,369 字节构建（SHA-256
`18a0140bf499faa1b01e06a28a9065e3a966f09bc6b938168dd1de70b84962d7`，包装函数 `0x6fa0`/`0x7000`）已部署到
Steam Deck：service run 通过（2 hooks），运行日志确认 `xac: keymap loaded`、`xac: game Swap Jump Controls on`；
但能力菜单中 A 仍为取消、B 仍为确认，促成了上面的 16,708 构建修正。

- 新增 `ShortCutMainItem_00` 到 `UiContext` 的显式菜单屏幕名集合，并把它从 gameplay focus 名单移出。
  1.4.3 的 L 能力菜单打开时没有焦点框，按打开屏幕列表识别。
- `ShortCut_00`（D-pad 快捷选择条）、`AutoBuilder_00`、`CameraPointer_00` 仍为普通游戏语义。
- 能力菜单打开时 `InputRemapper` 使用 `[menu]` 映射（默认 `a = confirm`），A 不跳跃；进入/退出时按住 A 的
  目标发生变化，沿用全键位的按住抑制逻辑。
- 主机侧测试更新并通过：新增“能力菜单无焦点也在屏幕列表中时是菜单”“能力菜单有焦点时也是菜单”，
  并把快捷选择条、Autobuild、Purah Pad 相机保留为 gameplay。
- 静态 `check_record`/`reach_check` 合成检查通过；尚未部署/重启，Steam Deck service run 与实机能力菜单测试待完成。

## 与 v0.5.2 的兼容性对比

源码对比显示，v0.5.2 和 v0.5.3 的以下内容相同：`docs/mods.md` 的插件说明、`tools/exefs_plugins.py`、
`recomp/layout.py`、`runtime/plugin_init.c`、`runtime/loader.c`、`runtime/menu_cursor.c` 的 1.4.3 `ScreenMgr`
偏移、`runtime/input_map.c` 的 Xbox 布局。v0.5.3 新增了 PLT direct 绑定（`runtime/pltdirect.h`），GOT 被启动期改写后
经 `rt_plt_miss` 走 `rt_dispatch`；v0.5.2 的 PLT 本来就经 `rt_dispatch`。**本 MOD 只在 v0.5.3 目标上构建，
v0.5.2 未实机验证。**

## 构建环境

- devkitA64 GCC 15.2.0（devkitPro 2026 年工具链）
- CMake 3.31.6
- GNU Make
- 主机：Ubuntu，g++ 15.2.0

## 构建产物

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `build/subsdk9` / `release/Xbox A Jump Confirm/exefs/subsdk9` | 17,207 字节 | `6ffbb6b2d208bc4cbfa0263cef1e6e6d02f49fffda53c47a416b6c8008df3995` |
| `romfs/xac.ini` / `release/Xbox A Jump Confirm/romfs/xac.ini` | 1,285 字节 | `bfcfcc0be11b05e649865180301bad31372576f442d6d53d05f7c29b16e966c9` |

历史构建（已通过 service run 的 9,626 字节版本）：`4d4c21a2c8d08ba8b2d49a9da757df01d71959097d696562a20028836710e6e4`。

ZIP 包校验值在包外另行生成（见 `release/Xbox-A-Jump-Confirm.zip.sha256`），避免把 ZIP 自身的哈希写进 ZIP。

NSO 中的关键项：

- `DT_INIT`：`0x4010` → `exl_module_init`
- 导出：`xac_get_npad_states_full_key` @ `0x72c0`、`xac_get_npad_states_handheld` @ `0x7320`
- `JUMP_SLOT` 导入：
  - `_ZN2nn3hid13GetNpadStatesEPNS0_16NpadFullKeyStateEiRKj`
  - `_ZN2nn3hid13GetNpadStatesEPNS0_17NpadHandheldStateEiRKj`
  - `_ZN2nn2oe17GetDisplayVersionEPNS0_14DisplayVersionE`
- 没有 `malloc`/`free` 导入，也没有 `__main_start`/`__sdk_start` 形式的绝对 main/sdk 函数地址。

## 已完成的检查

1. `make test`：主机侧测试全部通过。
2. 修复后的插件 ELF/NSO 检查：两个包装函数已导出，目标动态导入已生成，`exl_init` 只保留模块布局读取。
3. 使用 TOTKRecomp v0.5.3 的 `tools/exefs_plugins.py` 中的 `check_record` / `reach_check` 对合成记录做了静态检查：
   - 两个指向插件函数的 GOT 数据写被识别为 data hook，目标为 `plugin0+0x5130`（full-key）和
     `plugin0+0x5210`（handheld）；
   - 可达代码只引用两个 `nn::hid::GetNpadStates`（由游戏 main 导入，允许）；
   - 该静态检查没有替代真实的服务运行。
4. 使用实际游戏的 `main` NSO 验证 `FindJumpSlot`，得到上述两个真实 `JUMP_SLOT` 地址。
5. 修复后的构建在 Steam Deck 上通过真实 service run（见上一节）。
6. 运行中的 `logs/totk.log` 已出现插件 init、两个 hooked 状态和 `context gameplay` → `context menu` 切换
   （9,626 字节构建）。
7. 16,267 字节构建：service run 通过（2 hooks），实际游戏运行时可读到 `xac: game Swap Jump Controls on`，
   但 `rom:/xac.ini` 在 TOTK 中不存在（实际 RomFS 挂载为 `content:`），因此键位回退到默认值。
8. 16,337 字节构建：`make test` 通过；静态 `check_record`/`reach_check` 接受新增的 `nn::fs` 只读导入和
   两个 GOT data hook；配置文件路径改为 `content:/xac.ini` 并留回退。Steam Deck 上 service run 通过（2 hooks），
   实际游戏日志确认 `xac: keymap loaded`、`xac: game Swap Jump Controls on` 和 `content:/xac.ini` 读取成功。
9. 16,369 字节构建：部署到 Steam Deck，service run 通过；能力菜单识别为 menu context。
10. 16,708 字节构建：曾加入能力菜单 A/B 交换、按动作令牌的按住抑制和 `xac: context ability menu` 日志；主机侧测试、
    静态检查与 Steam Deck service run 通过，运行日志确认 `xac: context ability menu`。
11. 17,556 字节构建：新增 `AbilityState` 玩家动作状态检测；Steam Deck service run 通过，运行日志确认
    `xac: context ability mode`；但 A/B 交换导致所有技能异常，17,207 已移除交换。
12. 当前 17,207 字节构建：移除能力上下文的 A/B 交换，能力轮盘/技能状态直接使用 `[menu]` 映射；`TestAbilityState`
    和更新后的按住抑制测试通过；静态检查通过。Steam Deck 部署后的 service run 与 T17/T18 实机测试待回传。

## 尚未完成（必须在验证人的机器上做）

1. 当前 17,207 字节构建的部署与 service run 已完成；16,337/16,369/16,708/17,556 构建均通过 service run 和
   配置/选项读取。T01–T18 的逐项人工验收记录待验证人按下列项目确认。
2. 按 README 的 T01–T18 在 Steam Deck 上逐项确认按键行为，重点是：
   - T01/T02：普通游戏 A 跳、长按不确认；
   - T03–T07：背包/装备/地图/商店/对话选择中 A 只确认；
   - T08：菜单关闭时按住 A 不产生额外跳跃或确认；
   - T09/T10：默认配置且 Swap Jump Controls 关闭时，Xbox X 跳跃、B 奔跑、Y 攻击；
   - T11：F1 设置菜单不被误判；
   - T12：Space/E 的已知映射限制；
   - T13：快捷选择条、Autobuild、Purah Pad 相机等特殊 UI 不被当成菜单；
   - T16：游戏内 Swap Jump Controls 开/关，以及修改 `romfs/xac.ini` 后重启游戏（不重新构建）生效；
   - T17：按住 L 打开能力菜单时 Xbox A = 确认/选择（Switch A）、B = 取消（Switch B），A 不跳跃；日志出现
     `xac: context ability menu`；退出能力菜单时按住 A 不产生额外跳跃。
   - T18：选中通天后进入/使用能力时日志出现 `xac: context ability mode`，Xbox A = 使用/确认（Switch A）、
     B = 取消（Switch B），A 不跳跃；退出能力后回 `xac: context gameplay`。
3. 保留出现问题的 `totk.log`、Mods 页面文字和按键场景记录。
4. 如需发布正式成品，验证人应保留完整 T01–T18 记录。

## 验证路径

需求方选择 **Steam Deck / SteamOS（以游戏内测试为主）**，并提供 SSH 访问以便观察日志。
具体安装、日志和 T01–T18 操作步骤见 [STEAMDECK_TESTING.md](STEAMDECK_TESTING.md)。
首轮 service run 崩溃日志已读取并用于修复；9,626、16,267、16,337、16,369、16,708、17,556、17,207 字节构建的
service run 均已通过（2 hooks），运行日志已确认键位配置、游戏内设置、能力菜单/技能状态识别。当前 17,207 字节
（移除能力上下文 A/B 交换，恢复 A=使用/确认、B=取消）构建已由用户确认提交；T01–T18 的逐项人工记录见上方清单。
