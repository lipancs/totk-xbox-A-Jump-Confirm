# Xbox A Jump Confirm

**简体中文** | [English](README.en.md)

一个用于 **TOTKRecomp** 的独立 ExeFS 代码插件：默认配置下，在普通游戏状态下把 Xbox A 变成跳跃，在游戏内菜单中保持确认；
其他按键保持 TOTKRecomp `pad_layout = xbox` 的实际行为。键位可通过 `romfs/xac.ini` 配置，修改后不需要重新构建插件。

- GitHub 仓库：<https://github.com/lipancs/totk-xbox-A-Jump-Confirm>
- 下载发布版：<https://github.com/lipancs/totk-xbox-A-Jump-Confirm/releases>

- 目标游戏：**The Legend of Zelda: Tears of the Kingdom 1.4.3**
- 目标运行器：**TOTKRecomp v0.5.3 Stable**（tag `63570a36`，2026-12-14；相关输入/插件文件在默认分支 `386de51` 与该 tag 一致）
- 兼容性：v0.5.2 的插件加载工具、1.4.3 `ScreenMgr` 偏移和 Xbox 映射与 v0.5.3 相同；但 v0.5.2 的 PLT 调度实现更旧，
  本 MOD **没有在 v0.5.2 上实机验证**。推荐 v0.5.3；如果你在 v0.5.2 上测试，请注明版本。
- MOD 名称：**Xbox A Jump Confirm**
- 插件文件：`exefs/subsdk9`
- 许可证：GPL-2.0（因为使用了 GPL-2.0 的 exlaunch 框架；见 `LICENSE`）

## 功能

| 输入 | 普通游戏（默认配置） | 游戏内菜单（默认配置） |
|---|---|---|
| Xbox A | 游戏当前的跳跃动作（Swap Jump Controls 关: Switch X；开: Switch B） | 确认/选择（Switch A） |
| Xbox B | 保持游戏的原始映射（关: 奔跑；开: 跳跃） | 取消/返回（Switch B） |
| Xbox X | 保持游戏的原始映射（关: 跳跃；开: 奔跑） | 保持游戏原有行为 |
| Xbox Y | 攻击（Switch Y） | 保持游戏原有行为 |

注意：在 TOTKRecomp v0.5.3 的 `pad_layout = xbox` 下，Xbox X 本来就是 Switch X（跳跃），Xbox Y 是 Switch Y（攻击）。
默认配置只改变 A 的语义，不交换 X/Y；B/X/Y 保持游戏的原始映射，所以游戏内 **Swap Jump Controls** 打开时，
游戏本身会把 B 变成跳跃、X 变成奔跑，A 会跟随游戏当前的跳跃键（Switch B）。如果你希望 B 永远奔跑、X 永远跳跃
（忽略游戏内设置），在 `romfs/xac.ini` 里写 `b = run`、`x = jump` 即可，不需要重新构建。
原始方案中的“Xbox X=攻击、Xbox Y=跳跃”与实际布局相反，已按实际布局更正。

“游戏内菜单”取 TOTK 自己的 UI 状态：

- 当前焦点框所在的菜单屏幕（背包、装备、地图、系统界面、商店、对话选项等）；
- `MessageDialog_00`（对话文本框/选择框）；
- `Title_00`（标题菜单）、`Pouch_00`（暂停菜单根）、`SystemLoadList_00` / `SystemSaveLoad_00`（读档/存档列表和确认）；
- `ShortCutMainItem_00`（按住 L 打开的 L 能力菜单/能力轮盘；1.4.3 上它打开时没有焦点框，需要通过打开的屏幕列表识别）；
- Purah Pad 的 `AppMenuOverlay_00` + `AppMenuBG_00`（背包、地图、System 等）；
- `LoadingFade_00` / `EventFade_00`：读取或事件淡入淡出期间不是普通游戏，A 保持原义，避免在淡出结束的那一帧变成跳跃；
- 玩家正在使用能力的技能状态（`VERB_USE_SPECIAL_POWER`，例如通天术）：它不是屏幕名，由玩家动作状态识别；
- L 能力菜单（`ShortCutMainItem_00`，能力轮盘）按游戏内菜单处理，直接使用 `[menu]` 映射（默认
  `a = confirm` → Switch A、`b = mirror` → Switch B），**不交换 A/B**；
- 选中能力后进入/使用能力的技能状态（例如通天术）单独识别为 `xac: context ability mode`，不再混在普通游戏中：
  读取玩家动作状态中的 `VERB_USE_SPECIAL_POWER`（61），同样按 `[menu]` 映射处理，Xbox A=使用/确认（Switch A）、
  B=取消（Switch B），A 不会跳跃；退出能力后回到 `xac: context gameplay`；
- TOTK 原生的能力操作是 **A 使用/确认、B 取消**；早先构建误加了能力上下文的 A/B 交换，导致所有能力表现为
  A 取消/B 确认，当前构建已移除该交换；
- D-pad 快捷选择条（`ShortCut_00`）、Autobuild 列表（`AutoBuilder_00`）、Purah Pad 相机（`CameraPointer_00`）
  等“游戏内 UI”仍然保持普通游戏语义。

## 键位配置（无需重新构建）

配置文件随 MOD 一起发布：

```text
mods/Xbox A Jump Confirm/romfs/xac.ini
```

修改后**完全退出并重新启动游戏**即可生效，不需要重新构建插件。TOTKRecomp 会在启动时校验 RomFS overlay 的文件身份，
所以请在游戏退出后编辑；不要在游戏运行时修改该文件。

文件按 `[gameplay]`（普通游戏）和 `[menu]`（游戏内菜单）两组，每个物理键 `a` / `b` / `x` / `y`
（对应 Xbox A / B / X / Y）可以设一个动作：

| 动作 | 含义 |
|---|---|
| `jump` | 游戏当前的跳跃动作：Swap Jump Controls 关时是 Switch X，开时是 Switch B |
| `run` | 游戏当前的奔跑动作：关时是 Switch B，开时是 Switch X |
| `attack` | Switch Y（攻击） |
| `confirm` | Switch A（确认） |
| `cancel` | Switch B（取消） |
| `mirror` | 保留这个物理键原本的 Switch 映射，由游戏自身决定 |
| `none` | 这个物理键不再产生输入 |
| `switch_a` / `switch_b` / `switch_x` / `switch_y` | 固定到指定 Switch 按钮，不受游戏内设置影响 |

默认的 `romfs/xac.ini` 是：

```ini
[gameplay]
a = jump
b = mirror
x = mirror
y = mirror

[menu]
a = confirm
b = mirror
x = mirror
y = mirror
```

默认普通游戏中 A 是跳跃，B/X/Y 跟随游戏自身的映射；菜单中 A 确认，B/X/Y 跟随游戏自身映射。

两个常用示例：

1. **无论游戏内 Swap Jump Controls 开还是关，都让 A、X 跳跃，B 奔跑，Y 攻击：**

   ```ini
   [gameplay]
   a = jump
   b = run
   x = jump
   y = mirror
   ```

2. **只让 A 跳跃，X 不再跳跃（可选改成攻击）：**

   ```ini
   [gameplay]
   a = jump
   b = mirror
   x = none        # 或 x = attack
   y = mirror
   ```

L 能力菜单（`ShortCutMainItem_00`）和玩家正在使用能力时（`VERB_USE_SPECIAL_POWER`，日志
`xac: context ability mode`）都使用 `[menu]` 映射，**不交换 A/B**：默认 `a = confirm` 输出 Switch A（使用/确认），
`b = mirror` 输出 Switch B（取消）。快捷选择条（`ShortCut_00`）、Autobuild 和 Purah Pad 相机不在菜单映射里，
仍按 `[gameplay]` 映射。

游戏内的 **Options → Controls → Swap Jump Controls** 是另一项独立设置：每次从游戏菜单返回普通游戏时，插件会重新读取它，
所以切换该选项后不需要重启或重建。打开它时，游戏本身会把跳跃移到 Switch B、奔跑移到 Switch X；上面的语义动作
（`jump` / `run`）会自动跟随它，`mirror` 也会保留游戏原生映射。若你要绕过该设置固定 B/X 的行为，就使用 `run` / `jump`
动作，把它们分别映射到 B 和 X。

配置文件最多读取 2048 字节；文件缺失或没有有效条目时使用默认键位。若配置里有无法识别的行，插件会在 `totk.log`
里输出 `xac: keymap has invalid entries; valid entries applied` 并继续使用能识别的条目。

按钮提示图标不会随自定义配置自动改变，仍然显示游戏原本为该 Switch 按钮绘制的图标。

## 已知限制（重要）

**键盘 E 会同时受到本 MOD 影响。** TOTKRecomp 把 SDL3 手柄、键盘和鼠标合并成同一个 Switch 控制器；游戏内的 ExeFS 插件只能看到合并后的 Switch A 位，看不到这个位来自 Xbox A 还是键盘 E。因此在**默认配置**下，普通游戏中：

- Xbox A 和键盘 E 都变成跳跃；
- 在菜单中，两者都保持确认。

若你在 `romfs/xac.ini` 里修改了 A（或 B/X/Y）的目标动作，任何通过键盘或鼠标注入同一个 Switch 面板位的输入也会跟随该配置。这是当前只有 ExeFS 插件能改游戏 `main`、不能改输入层的直接结果。要完全隔离键盘 E，只能在 TOTKRecomp 运行时输入层（`runtime/input*.c`）实现，而不是作为一个 ExeFS 插件。这个限制已得到需求方的确认，T12 的键盘验收项应按此调整。

其他限制：

- 键位配置只在启动游戏时读取一次；修改 `romfs/xac.ini` 后请重启游戏（不需要重新构建插件）。游戏内的
  Swap Jump Controls 不需要重启，返回普通游戏时会重新读取。
- 可配置的是四个 Xbox 面板键；摇杆、肩键、扳机和键盘的其余映射不由本 MOD 修改。
- 一个物理键只能配置成一个动作，因此不会让一个物理 A 同时注入 Switch A 和 Switch X。
- 仅支持 TOTK 1.4.3。插件初始化时会通过 `nn::oe::GetDisplayVersion` 检查版本；不是 1.4.3 时保持空闲，不修改输入。
- 本 MOD 不修改 F1 的 TOTKRecomp 设置菜单；F1 菜单打开时游戏收不到输入。
- 不修改按钮提示图标、不修改 `totk.ini`、不修改 `bind_A`/`bind_X`。

## 安装

1. 启动 TOTKRecomp，按 `F1`（或 `Esc` / 手柄 Minus+Plus）打开设置菜单。
2. 进入 **Mods** 页面，选择 **Open mods folder**。
3. 在 `mods` 目录下创建 `Xbox A Jump Confirm` 文件夹。
4. 把本仓库的 `exefs/subsdk9` 放到 `Xbox A Jump Confirm/exefs/subsdk9`，把 `romfs/xac.ini` 放到
   `Xbox A Jump Confirm/romfs/xac.ini`：

   ```text
   <TotKRecomp 安装目录>/
   └── mods/
       └── Xbox A Jump Confirm/
           ├── exefs/
           │   └── subsdk9
           └── romfs/
               └── xac.ini
   ```

5. 首次加入代码插件后，TOTKRecomp 需要重建一次；按官方流程等待重建完成。
6. 回到 Mods 页面启用 `Xbox A Jump Confirm`，重启游戏。

`main.npdm` 不属于本 MOD 的发布包；TOTKRecomp 使用自己的共享 `main.npdm`。

### 日志检查

插件会在 `logs/totk.log` 中输出 `xac:` 开头的行。正常安装应看到：

```text
xac: Xbox A Jump Confirm init
xac: full-key GetNpadStates hooked
xac: handheld GetNpadStates hooked
```

启动时读取完 `romfs/xac.ini` 后还会输出：

```text
xac: keymap loaded
```

如果配置文件读不到或其内容有错，会输出：

```text
xac: cannot read content:/xac.ini; using the default keymap
xac: keymap has invalid entries; valid entries applied
```

游戏运行时会按上下文切换额外输出（首次读取手柄时输出当前上下文，之后每次切换一条）：

```text
xac: context menu
xac: context gameplay
```

普通游戏中的跳跃键由游戏内 Swap Jump Controls 决定；插件读取到该值时会输出：

```text
xac: game Swap Jump Controls on
xac: game Swap Jump Controls off
```

这可以直接看出插件当前是否把游戏判定为菜单。两种控制器状态都可能在日志中出现；只要至少一个被 hook 即可。若看到：

```text
xac: game is not 1.4.3; idle
xac: no GetNpadStates GOT slot was hooked; idle
```

说明版本不符合或游戏导入表与预期不同；插件不会生效，但不会修改输入。

调试时可把 `plugin_trace = 1` 写入 `totk.ini` 的 `[mods]` 段（或设置环境变量 `TOTK_PLUGIN_TRACE=1`）后启动；
`logs/totk.log` 会记录插件 hook entry 的首次调用（`plugins: hook entry ... reached`）。菜单状态异常时，可同时设置
`TOTK_MENU_CURSOR_LOG=1`，日志会列出 TOTKRecomp 当前读到的游戏 UI 屏幕名称，便于和本插件使用同一组 `ScreenMgr` 偏移的判定对照。

## 测试

Steam Deck / SteamOS 上的完整实操步骤见 [STEAMDECK_TESTING.md](STEAMDECK_TESTING.md)。

### 主机侧核心测试

不需要 Switch 工具链或游戏文件：

```sh
make test
```

测试覆盖：

- A 在游戏/菜单中的默认映射与释放；
- Xbox X 的 Switch X 位在默认配置下保持不变；
- 菜单与游戏切换时按住 A 不会产生额外跳跃或确认；
- 自定义键位配置解析、语义动作（`jump`/`run`）、`mirror` / `none` / 固定 Switch 键的映射；
- 自定义键位在上下文切换时按住不产生额外动作；
- `romfs/xac.ini` 的解析和默认键位；
- 菜单焦点消失但屏幕仍打开时的菜单保持；
- 对话、Purah Pad 菜单、地图、Scope、L 能力菜单、`VERB_USE_SPECIAL_POWER` 技能状态与快捷选择等 UI 上下文；
- 通过内存中的 NSO 镜像解析 `JUMP_SLOT` GOT 项。

### 游戏内验收（进行中）

9,626 字节构建已在 Steam Deck（TOTK 1.4.3、TOTKRecomp 0.5.3+63570a36）上通过插件 service run：
`plugin0` 被接受，2 个 GOT data hook 生效，运行日志出现 `xac: Xbox A Jump Confirm init` 以及
`xac: context gameplay` / `xac: context menu`。16,267 字节中间构建的 service run 也通过，但它的
`rom:/xac.ini` 路径在 TOTK 中不存在（游戏把 RomFS 挂载为 `content:`），因此配置回退到默认值；当前 16,337 字节
构建改为读取 `content:/xac.ini` 并保留回退，service run 已通过，运行日志确认 `xac: keymap loaded` 和
`xac: game Swap Jump Controls on`。16,369 字节构建把 L 能力菜单（`ShortCutMainItem_00`）纳入菜单上下文；16,708 字节
构建加入 `xac: context ability menu` 日志。16,708/17,556 构建曾在能力上下文交换 A/B，并被部署验证过日志；但用户实测
**所有技能异常**。已确认 TOTK 原生的能力操作是 A=使用/确认、B=取消，当前 **17,207 字节**构建移除能力轮盘和技能状态的
A/B 交换，保留能力轮盘/`xac: context ability mode` 识别与日志，二者直接使用 `[menu]` 映射。17,207 已部署到 Steam Deck
并通过 service run（2 hooks），启动日志确认 `xac: keymap loaded`、`xac: game Swap Jump Controls on`；用户确认提交该版。
T01–T18 的逐项人工记录见 `VERIFICATION.md`。
按键行为仍需按下列项目在实机上确认后，才能把发布包标记为“已验证”：

| 编号 | 场景 | 预期 |
|---|---|---|
| T01 | 普通游戏短按 Xbox A | 只跳跃 |
| T02 | 普通游戏长按 Xbox A | 不触发确认 |
| T03 | 背包短按 Xbox A | 只确认/选择 |
| T04 | 装备界面短按 Xbox A | 只确认/装备 |
| T05 | 地图短按 Xbox A | 只执行当前焦点确认 |
| T06 | 商店短按 Xbox A | 只确认/购买选择 |
| T07 | 对话选择 | 选择当前选项 |
| T08 | 关闭菜单时按住 A | 不产生额外跳跃或确认 |
| T09 | 普通游戏按 Xbox X | 默认配置、Swap Jump Controls 关闭时跳跃 |
| T10 | 普通游戏按 Xbox B | 默认配置、Swap Jump Controls 关闭时奔跑 |
| T11 | 打开 F1 设置菜单 | 不被误判为游戏菜单 |
| T12 | 键盘 Space / E | Space 跳跃；E 在普通游戏中跳跃（已知限制），在菜单中确认 |
| T13 | D-pad 快捷选择条 / Autobuild / Purah Pad 相机 | 保持普通游戏语义，不被当成菜单 |
| T14 | 关闭/启用 MOD 并重启 | 可正常重建、启用、停用 |
| T15 | `totk.log` | 无插件初始化错误或 hook 冲突 |
| T16 | 游戏内 Swap Jump Controls 开/关，以及修改 `romfs/xac.ini` | 默认配置下 A 在两种状态都跳跃，B/X 跟随游戏设置；修改键位后重启游戏即可生效，无需重新构建插件 |
| T17 | 按住 L 打开能力菜单（能力轮盘），以及退出能力菜单 | 按游戏内菜单处理（不交换 A/B）：Xbox A = 确认/选择（输出 Switch A）、B = 取消（输出 Switch B），A 不跳跃；退出时按住 A 不产生额外跳跃 |
| T18 | 选择通天术等能力后进入/使用能力，再退出 | 日志为 `xac: context ability mode`；使用 `[menu]` 映射（不交换 A/B），Xbox A = 使用/确认（输出 Switch A）、B = 取消（输出 Switch B），A 不跳跃；退出后回到 `xac: context gameplay` |

边界测试仍应覆盖菜单淡入/淡出、标签切换、地图往返、对话自动推进、商店确认/取消、手柄断开/重连、窗口失焦、与其他输入或菜单类 MOD 同时启用。

## 构建

### 依赖

- devkitPro **devkitA64**（含 libnx、switch-tools）
- `DEVKITPRO` 环境变量指向 devkitPro 根目录
- CMake 3.21+、GNU Make
- 主机 `g++`（仅用于主机侧核心测试）

### 构建插件

```sh
make
```

输出：

- `build/subsdk9`（NSO 插件文件）
- `build/main.npdm`（构建产物，不随 MOD 发布包发布）

可手动复制 `build/subsdk9` 到 Mods 目录，或运行 `scripts/package.sh` 生成 `release/` 目录结构。

### 验证构建产物（可选）

有游戏文件和 TOTKRecomp 构建环境时，建议在放入 `mods` 前先运行插件服务检查：

```sh
python tools/exefs_plugins.py --exe build/<ver>/totk.exe --out <out> \
    --mods <install>/mods --exefs <install>/exefs \
    --patches recomp/patches-v143.txt \
    --patches-out <out>/patches-plugins.txt \
    --status <out>/plugins.status
```

具体参数和路径以本机 TOTKRecomp 版本的 `docs/mods.md` 与 `tools/exefs_plugins.py` 为准。

## 实现说明

- 插件通过在自己的 `DT_INIT` 中解析 `main` 的 `MOD0`/`.dynamic` 表，找到
  `nn::hid::GetNpadStates` 的 `JUMP_SLOT` GOT 项，并把 GOT 项改写为插件函数。
- 游戏每次读取手柄都会进入插件包装函数；包装函数先调用原有的 `GetNpadStates`，再根据当前游戏 UI 上下文改写返回的 Npad 按钮字。
- 菜单判定读取 `main+0x3acf960` 的 `eui::ScreenMgr::sInstance` 及屏幕/焦点对象，不调用游戏函数，也不修改游戏内存（除 GOT 重定向）。
- 切换上下文时，如果 A 在切换前已经按住，则本次按住会在新上下文中被抑制到松开为止；切换当次才按下的 A 允许按新上下文执行，因此不会吞掉有意的输入。
- 使用 TOTKRecomp 自己的菜单状态偏移（1.4.3）：
  - `ScreenMgr` 槽位 `main+0x3acf960`
  - 焦点框：`ScreenMgr+0x3f8` 的 `BoxCursorMgr`，控制项 `+0x28`，活动节点 `+0x58`，节点屏幕 `+0x20`
  - 屏幕状态 `+0x16e == 2`（opened）
  - 布局名：屏幕 `+0x28` → 布局 `+0x30` → 名称字符串

这些偏移来自 TOTKRecomp v0.5.3 的 `runtime/menu_cursor.c`，并受 TOTK 1.4.3 版本检查保护。

- `romfs/xac.ini` 在启动后第一次读取手柄时读入；普通游戏的 Swap Jump Controls 值从游戏的
  `save:/option.sav`（key `0xef35e764`，值在偏移 `0x34`）读取，并在每次从游戏菜单返回普通游戏时刷新。
  `mirror` 保留该物理键的原生 Switch 位，`jump` / `run` 根据当前 Swap Jump Controls 选择 Switch X/B。
- 构建**不链接**模板自带的 `syms/` 绝对符号表（该目录已删除）。那是 Switch 加载布局 / 旧游戏版本的地址：
  TOTKRecomp 把插件放在 `sdk` 之后（本机布局 `plugin0 = 0x7005200000`），且目标游戏 1.4.3 的函数地址与模板
  自带的 1.2.1 符号不同。旧测试构建曾把 `malloc` 解析到错误的主程序地址，导致首次 service run 崩溃。
  现在所有外部调用都由 TOTKRecomp 通过动态导入解析；`exl_init` 只读取模块布局，不创建 patcher/virtmem，
  也不在 init 阶段分配内存。链接启用 `--gc-sections` 去除未使用的 exlaunch 代码。

## 目录结构

```text
Xbox-A-Jump-Confirm/
├── CMakeLists.txt
├── Makefile
├── README.md                    # 中文 README
├── README.en.md                 # 英文 README
├── CHANGELOG.md                 # 发布记录
├── LICENSE                      # GPL-2.0（exlaunch 框架）
├── THIRD_PARTY_NOTICES.md
├── VERIFICATION.md              # 构建与验证状态
├── STEAMDECK_TESTING.md         # Steam Deck / SteamOS 验证步骤
├── cmake/                       # devkitPro Switch CMake 工具
├── module/                      # subsdk9 的链接脚本和 NPDM 模板
├── romfs/
│   └── xac.ini                  # 可编辑键位配置
├── src/
│   ├── lib/                     # exlaunch 框架（GPL-2.0）
│   ├── nn/                      # exlaunch 的 nn 头
│   ├── program/main.cpp         # 插件入口
│   └── xac/
│       ├── main_module.*        # GOT/JUMP_SLOT 解析与改写
│       ├── npad_hook.*          # GetNpadStates 包装、配置读取与安装
│       ├── ui_context.*         # TOTK 1.4.3 菜单上下文
│       ├── ability_state.*      # TOTK 1.4.3 玩家能力状态（VERB_USE_SPECIAL_POWER）
│       ├── input_state.*        # 纯输入重映射状态机
│       ├── key_map.*            # 键位配置解析与动作定义
│       └── option_setting.*     # 读取 option.sav 的 Swap Jump Controls
├── tests/
│   ├── test_core.cpp
│   └── run_tests.sh
├── scripts/
│   └── package.sh
└── release/
    ├── Xbox A Jump Confirm/     # 解压到 mods 的文件夹
    └── Xbox-A-Jump-Confirm.zip
```

## 参考

- TOTKRecomp：<https://github.com/valentderah/totk-pc-recomp>
- TOTKRecomp v0.5.3 Release：<https://github.com/valentderah/totk-pc-recomp/releases/tag/v0.5.3>
- MOD 文档：<https://github.com/valentderah/totk-pc-recomp/blob/main/docs/mods.md>
- Controls 文档：<https://github.com/valentderah/totk-pc-recomp/blob/main/docs/controls.md>
- exlaunch：<https://github.com/shadowninja108/exlaunch>
- 菜单偏移参考：TOTKRecomp `runtime/menu_cursor.c`（MIT，部分源自 Weeping of the Empire）
