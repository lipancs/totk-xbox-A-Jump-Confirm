# Xbox A Jump Confirm

[简体中文](README.md) | **English**

An independent ExeFS code plugin for **TOTKRecomp**. With the default configuration, Xbox A performs the game's jump
action during gameplay and confirms in in-game menus; the other buttons keep TOTKRecomp's actual
`pad_layout = xbox` behavior. The key map can be changed in `romfs/xac.ini`; no plugin rebuild is required.

- GitHub repository: <https://github.com/lipancs/totk-xbox-A-Jump-Confirm>
- Releases: <https://github.com/lipancs/totk-xbox-A-Jump-Confirm/releases>

- Target game: **The Legend of Zelda: Tears of the Kingdom 1.4.3**
- Target runtime: **TOTKRecomp v0.5.3 Stable** (tag `63570a36`, 2026-12-14; the relevant input/plugin files are
  identical in the default branch `386de51` and that tag)
- Compatibility: v0.5.2's plugin loader, 1.4.3 `ScreenMgr` offsets and Xbox layout are the same as v0.5.3; however,
  v0.5.2 uses an older PLT dispatch implementation, and this MOD **has not been tested on v0.5.2**. v0.5.3 is
  recommended; if you test on v0.5.2, please report that version.
- MOD folder name: **Xbox A Jump Confirm**
- Plugin file: `exefs/subsdk9`
- License: GPL-2.0 (the project uses the GPL-2.0 exlaunch framework; see `LICENSE`)

## Features

| Input | Gameplay (default) | In-game menus (default) |
|---|---|---|
| Xbox A | The game's current jump action (Swap Jump Controls off: Switch X; on: Switch B) | Confirm/select (Switch A) |
| Xbox B | The game's native mapping (off: run; on: jump) | Cancel/back (Switch B) |
| Xbox X | The game's native mapping (off: jump; on: run) | Keep the game's native behavior |
| Xbox Y | Attack (Switch Y) | Keep the game's native behavior |

Note: in TOTKRecomp v0.5.3 with `pad_layout = xbox`, Xbox X is already Switch X (jump) and Xbox Y is Switch Y
(attack). The default configuration changes only A's semantics and does not swap X/Y; B/X/Y keep the game's native
mapping. Therefore, when the in-game **Swap Jump Controls** option is on, the game itself makes B jump and X run, and
A follows the game's current jump button (Switch B). If you want B to always run and X to always jump (ignoring the
in-game option), set `b = run` and `x = jump` in `romfs/xac.ini`; no rebuild is required.
The original proposal had "Xbox X = attack, Xbox Y = jump" reversed; this was corrected to the actual layout.

"Game menu" is determined from TOTK's own UI state:

- A menu screen with the current focus box (inventory, equipment, map, System, shops, dialogue choices, etc.);
- `MessageDialog_00` (dialogue box/choice);
- `Title_00` (title screen), `Pouch_00` (pause menu root), `SystemLoadList_00` / `SystemSaveLoad_00` (load/save lists
  and confirmations);
- `ShortCutMainItem_00` (the L ability menu/ability wheel; on 1.4.3 it opens without a focus box, so the open screen
  list is used);
- The Purah Pad's `AppMenuOverlay_00` + `AppMenuBG_00` (inventory, map, System, etc.);
- `LoadingFade_00` / `EventFade_00`: loading/event fades are not gameplay, so A keeps its normal meaning and does not
  become a jump on the frame the fade ends;
- The active ability mode (for example Ascend): this is not a screen name; it is detected from the player's action
  state via `VERB_USE_SPECIAL_POWER`;
- The L ability menu (`ShortCutMainItem_00`, the ability wheel) is treated as an in-game menu. It uses the ordinary
  `[menu]` mapping unchanged (default `a = confirm` → Switch A, `b = mirror` → Switch B) and **does not swap A/B**;
- After choosing an ability and entering/using its skill state (for example Ascend), the state is separately reported
  as `xac: context ability mode` instead of ordinary gameplay. The player action state
  `VERB_USE_SPECIAL_POWER` (61) is read and the state uses the same `[menu]` mapping: Xbox A = use/confirm (Switch A),
  B = cancel (Switch B), and A does not jump. Exiting the ability returns to `xac: context gameplay`;
- TOTK's native ability controls are **A = use/confirm, B = cancel**. Earlier builds mistakenly swapped A/B in ability
  contexts and made every ability show A cancel / B confirm; that swap has been removed;
- The D-pad quick-select strips (`ShortCut_00`), Autobuild's list (`AutoBuilder_00`), and the Purah Pad camera
  (`CameraPointer_00`) remain gameplay.

## Key configuration (no rebuild)

The configuration file is shipped with the MOD:

```text
mods/Xbox A Jump Confirm/romfs/xac.ini
```

After editing it, **fully exit and restart the game**; do not rebuild the plugin. TOTKRecomp validates the RomFS
overlay file identity at startup, so edit the file while the game is stopped and do not change it while the game is
running.

The file is grouped into `[gameplay]` (ordinary gameplay) and `[menu]` (in-game menus). Each physical button
`a` / `b` / `x` / `y` (Xbox A / B / X / Y) can be assigned one action:

| Action | Meaning |
|---|---|
| `jump` | The game's current jump action: Switch X when Swap Jump Controls is off, Switch B when on |
| `run` | The game's current run action: Switch B when off, Switch X when on |
| `attack` | Switch Y (attack) |
| `confirm` | Switch A (confirm) |
| `cancel` | Switch B (cancel) |
| `mirror` | Keep that physical button's native Switch mapping (as decided by the game) |
| `none` | Suppress that physical button |
| `switch_a` / `switch_b` / `switch_x` / `switch_y` | Map directly to that Switch button, ignoring the game setting |

The default `romfs/xac.ini` is:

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

With the defaults, A jumps in gameplay and B/X/Y keep the game's native mapping; in menus A confirms and B/X/Y keep
their native mapping.

Two common examples:

1. **Make A and X jump, B run, and Y attack regardless of Swap Jump Controls:**

   ```ini
   [gameplay]
   a = jump
   b = run
   x = jump
   y = mirror
   ```

2. **Let only A jump and stop X from jumping (optionally make X attack):**

   ```ini
   [gameplay]
   a = jump
   b = mirror
   x = none        # or x = attack
   y = mirror
   ```

The L ability menu (`ShortCutMainItem_00`) and active ability mode (`VERB_USE_SPECIAL_POWER`, logged as
`xac: context ability mode`) both use `[menu]` unchanged, **without swapping A/B**: the default `a = confirm` outputs
Switch A (use/confirm) and `b = mirror` outputs Switch B (cancel). Quick-select strips (`ShortCut_00`), Autobuild and
the Purah Pad camera are not menu contexts and use `[gameplay]`.

The in-game **Options → Controls → Swap Jump Controls** option is independent: the plugin rereads it whenever the
game returns from a menu to gameplay, so changing it needs neither a restart nor a rebuild. When it is on, the game
moves jump to Switch B and run to Switch X; the semantic actions `jump` / `run` follow that setting, and `mirror`
keeps the game's native mapping. To bypass the option and fix the B/X behavior, use the `run` / `jump` actions and
assign them to B and X.

The configuration file is read up to 2048 bytes. If it is missing or has no valid entries, the default mapping is
used. If a line cannot be recognized, the plugin logs
`xac: keymap has invalid entries; valid entries applied` and continues with the valid entries.

Button prompt icons do not change with custom mappings; the game still draws its original Switch-button icons.

## Known limitations (important)

**Keyboard E is also affected by this MOD.** TOTKRecomp merges the SDL3 gamepad, keyboard and mouse into one Switch
controller; an ExeFS plugin can only see the merged Switch A bit, not whether it came from Xbox A or keyboard E.
Therefore, with the **default configuration** in ordinary gameplay:

- Both Xbox A and keyboard E perform the jump action;
- In menus, both keep the confirm action.

If you change A (or B/X/Y) in `romfs/xac.ini`, any keyboard or mouse input that injects the same Switch face-button bit
also follows that configuration. This is a direct consequence of an ExeFS plugin being able to modify the game's
`main` but not the runtime input layer. Fully isolating keyboard E would require a change in TOTKRecomp's runtime input
layer (`runtime/input*.c`) rather than an ExeFS plugin. This limitation was accepted by the requester; T12's keyboard
acceptance item should be read with this in mind.

Other limitations:

- The key map is read once at game startup; after editing `romfs/xac.ini`, restart the game (no plugin rebuild).
  The in-game Swap Jump Controls value does not need a restart; it is reread when returning to gameplay.
- Only the four Xbox face buttons are configurable; sticks, shoulders, triggers and the rest of the keyboard mapping
  are not changed by this MOD.
- One physical button can have only one action, so one physical A never injects both Switch A and Switch X.
- Only TOTK 1.4.3 is supported. The plugin checks `nn::oe::GetDisplayVersion` at init and stays idle without changing
  input on any other version.
- The MOD does not modify TOTKRecomp's F1 settings menu; while F1 is open, the game does not receive input.
- The MOD does not change button prompt icons, `totk.ini`, or `bind_A`/`bind_X`.

## Installation

1. Start TOTKRecomp and press `F1` (or `Esc` / gamepad Minus+Plus) to open the settings menu.
2. Open the **Mods** page and choose **Open mods folder**.
3. Create the folder `Xbox A Jump Confirm` under `mods`.
4. Copy this repository's `exefs/subsdk9` to `Xbox A Jump Confirm/exefs/subsdk9`, and `romfs/xac.ini` to
   `Xbox A Jump Confirm/romfs/xac.ini`:

   ```text
   <TotKRecomp install directory>/
   └── mods/
       └── Xbox A Jump Confirm/
           ├── exefs/
           │   └── subsdk9
           └── romfs/
               └── xac.ini
   ```

5. The first time you add a code plugin, TOTKRecomp needs one rebuild; follow the normal rebuild flow and wait for
   it to finish.
6. Return to the Mods page, enable `Xbox A Jump Confirm`, and restart the game.

`main.npdm` is not part of the MOD release; TOTKRecomp uses its own shared `main.npdm`.

### Log checks

The plugin writes lines beginning with `xac:` to `logs/totk.log`. A normal installation should show:

```text
xac: Xbox A Jump Confirm init
xac: full-key GetNpadStates hooked
xac: handheld GetNpadStates hooked
```

After reading `romfs/xac.ini` at startup it also logs:

```text
xac: keymap loaded
```

If the configuration cannot be read or is invalid, it logs:

```text
xac: cannot read content:/xac.ini; using the default keymap
xac: keymap has invalid entries; valid entries applied
```

During play the plugin logs context changes (once when the first pad state is read, then whenever the context changes):

```text
xac: context menu
xac: context gameplay
xac: context ability menu
xac: context ability mode
```

The gameplay jump button is determined by the in-game Swap Jump Controls option; when the plugin reads it, it logs:

```text
xac: game Swap Jump Controls on
xac: game Swap Jump Controls off
```

This also shows whether the plugin currently considers the game to be in a menu. Both controller state streams may
appear in the log; at least one must be hooked. If you see:

```text
xac: game is not 1.4.3; idle
xac: no GetNpadStates GOT slot was hooked; idle
```

the game version is unsupported or the game's import table differs; the plugin stays idle and does not modify input.

For debugging, you can set `plugin_trace = 1` in the `[mods]` section of `totk.ini` (or set `TOTK_PLUGIN_TRACE=1`)
before starting the game; `logs/totk.log` then records the first hook-entry calls (`plugins: hook entry ... reached`).
If menu detection looks wrong, also set `TOTK_MENU_CURSOR_LOG=1`; the log then lists the game UI screen names read by
TOTKRecomp so you can compare them with the `ScreenMgr` offsets this plugin uses.

## Testing

Full step-by-step Steam Deck / SteamOS instructions are in [STEAMDECK_TESTING.md](STEAMDECK_TESTING.md).

### Host-side core tests

No Switch toolchain or game files are required:

```sh
make test
```

The tests cover:

- Default mapping and release for A in gameplay/menus;
- Xbox X staying Switch X under the default configuration;
- Suppressing a held A when switching between menu and gameplay;
- Parsing custom key maps and mapping `jump`/`run`, `mirror`/`none`, and literal Switch buttons;
- Holding a custom-mapped button across a context switch without producing an extra action;
- Parsing and defaults for `romfs/xac.ini`;
- Keeping the menu state when the focus box disappears but the screen remains open;
- UI contexts: dialogue, Purah Pad menus, map, Scope, L ability menu, `VERB_USE_SPECIAL_POWER` ability states and
  quick-select strips;
- Resolving the `JUMP_SLOT` GOT slots from the NSO image in memory.

### In-game acceptance (in progress)

The 9,626-byte build passed the plugin service run on Steam Deck (TOTK 1.4.3, TOTKRecomp 0.5.3+63570a36):
`plugin0` was accepted, both GOT data hooks were active, and `logs/totk.log` showed
`xac: Xbox A Jump Confirm init` and `xac: context gameplay` / `xac: context menu`. The 16,267-byte intermediate build
also passed the service run, but its `rom:/xac.ini` path does not exist in TOTK (the game mounts its RomFS as
`content:`), so the configuration fell back to defaults. The 16,337-byte build switched to `content:/xac.ini` with
fallbacks; its service run passed and the runtime log confirmed `xac: keymap loaded` and
`xac: game Swap Jump Controls on`. The 16,369-byte build treated the L ability menu (`ShortCutMainItem_00`) as a menu
context; the 16,708-byte build added the `xac: context ability menu` log. The 16,708/17,556 builds wrongly swapped A/B
in ability contexts; user testing found **every ability broken**. TOTK's native ability controls are A =
use/confirm, B = cancel. The current **17,207-byte** build removes the A/B swap from the ability wheel and ability
mode, keeps the L ability wheel / `xac: context ability mode` detection and logs, and uses `[menu]` unchanged. The
17,207 build has been deployed to Steam Deck and passed the service run (2 hooks); its startup log confirmed
`xac: keymap loaded` and `xac: game Swap Jump Controls on`. The user confirmed the build for commit. Per-item T01–T18
acceptance records are in `VERIFICATION.md`.

The following item matrix still needs to be confirmed on the device before the package can be called fully valid:

| ID | Scenario | Expected |
|---|---|---|
| T01 | Short-press Xbox A in gameplay | Jump only |
| T02 | Long-press Xbox A in gameplay | No confirm |
| T03 | Short-press Xbox A in inventory | Confirm/select only |
| T04 | Short-press Xbox A in equipment | Confirm/equip only |
| T05 | Short-press Xbox A on the map | Execute the focused map action only |
| T06 | Short-press Xbox A in a shop | Confirm/purchase selection only |
| T07 | Dialogue choice | Select the current option |
| T08 | Hold A while closing a menu | No extra jump or confirm |
| T09 | Press Xbox X in gameplay | Jumps with default config and Swap Jump Controls off |
| T10 | Press Xbox B in gameplay | Runs with default config and Swap Jump Controls off |
| T11 | Open the F1 settings menu | Not treated as a game menu |
| T12 | Keyboard Space / E | Space jumps; E jumps in gameplay (known limitation) and confirms in menus |
| T13 | D-pad quick-select strips / Autobuild / Purah Pad camera | Keep gameplay semantics, not treated as menus |
| T14 | Disable/enable the MOD and restart | Rebuilds, enables and disables normally |
| T15 | `totk.log` | No plugin init errors or hook conflicts |
| T16 | Toggle Swap Jump Controls and edit `romfs/xac.ini` | Default config: A jumps in both states, B/X follow the game setting; edit the config and restart (no rebuild) |
| T17 | Hold L to open the ability wheel, then exit | Treated as a game menu (no A/B swap): Xbox A = confirm/select (Switch A), B = cancel (Switch B), no jump; holding A across exit produces no extra action |
| T18 | Choose Ascend (or another ability), enter/use it, then exit | Logs `xac: context ability mode`; uses `[menu]` (no A/B swap): Xbox A = use/confirm (Switch A), B = cancel (Switch B), no jump; exiting returns to `xac: context gameplay` |

Boundary tests should also cover menu fade-in/out, tab switches, map round trips, dialogue auto-advance, shop
confirm/cancel, controller disconnect/reconnect, window focus loss, and enabling this MOD together with other input
or menu MODs.

## Building

### Dependencies

- devkitPro **devkitA64** (with libnx and switch-tools)
- `DEVKITPRO` environment variable pointing at the devkitPro root
- CMake 3.21+ and GNU Make
- Host `g++` (only for host-side core tests)

### Build the plugin

```sh
make
```

Outputs:

- `build/subsdk9` (the NSO plugin file)
- `build/main.npdm` (build output, not included in the MOD release package)

You can copy `build/subsdk9` to the Mods directory manually, or run `scripts/package.sh` to generate the `release/`
layout.

### Verify the build (optional)

If you have the game files and a TOTKRecomp build environment, it is recommended to run the plugin service check before
putting it in `mods`:

```sh
python tools/exefs_plugins.py --exe build/<ver>/totk.exe --out <out> \
    --mods <install>/mods --exefs <install>/exefs \
    --patches recomp/patches-v143.txt \
    --patches-out <out>/patches-plugins.txt \
    --status <out>/plugins.status
```

Use the parameter names and paths from your TOTKRecomp version's `docs/mods.md` and `tools/exefs_plugins.py`.

## Implementation notes

- The plugin parses `main`'s `MOD0`/`.dynamic` tables in its own `DT_INIT`, finds the `JUMP_SLOT` GOT entries for
  `nn::hid::GetNpadStates`, and patches those GOT entries to the plugin functions.
- Every time the game reads a controller state, the plugin wrapper runs: it first calls the original
  `GetNpadStates`, then rewrites the returned Npad button bits according to the current game UI context.
- Menu detection reads the game's `eui::ScreenMgr` object at `main+0x3acf960` and its screen/focus objects without
  calling game functions or modifying game memory (apart from the GOT redirection).
- When the context changes, a button that was already held before the switch is suppressed until released; a button
  pressed on the transition poll itself is allowed to act in the new context, so intentional input is not swallowed.
- Menu state uses TOTKRecomp's own 1.4.3 offsets:
  - `ScreenMgr` slot `main+0x3acf960`
  - Focus box: `ScreenMgr+0x3f8` → `BoxCursorMgr`, controls at `+0x28`, active node at `+0x58`, node screen at `+0x20`
  - Screen state `+0x16e == 2` (opened)
  - Layout name: screen `+0x28` → layout `+0x30` → name string
  - L ability wheel: open screen `ShortCutMainItem_00` (cached through the open-screen list)
- Ability mode detection uses the same 1.4.3 player action state as TOTKRecomp's ability camera:
  - Player root slot `main+0x3969918` → root object
  - Link at `+0x20`: unit at `+8`, id at `+0x10`; unit id at `+0x48`, proc at `+0x40`
  - Proc state +0x24 must not be 7..11; components at `+0x228`, action-state component at `+0x158`
  - Action-state slots at `+0x1f0` (5 slots); verb at `+0x28` (or `+0x4c` when `VERB_INVALID` 284)
  - Verb 61 (`VERB_USE_SPECIAL_POWER`) means an ability is being used
  All object pointers and vtables are validated before use.
- `romfs/xac.ini` is read on the first pad read after startup. The in-game Swap Jump Controls value is read from
  `save:/option.sav` (key `0xef35e764`, value at offset `0x34`) and refreshed whenever the game returns from a menu
  to gameplay. `mirror` keeps that physical button's native Switch bit; `jump` / `run` choose Switch X/B according to
  the current Swap Jump Controls value.
- The build does **not** link the template's absolute `syms/` symbol table (that directory has been removed). Those
  were addresses for the Switch load layout / an older game version: TOTKRecomp loads the plugin after `sdk` (on this
  machine `plugin0 = 0x7005200000`), and TOTK 1.4.3 function addresses differ from the template's 1.2.1 symbols. An
  old test build resolved `malloc` to the wrong main address and crashed on its first service run. All external calls
  are now resolved by TOTKRecomp through dynamic imports; `exl_init` only reads the module layout, does not create
  patchers/virtmem, and allocates no memory during init. Linking uses `--gc-sections` to remove unused exlaunch code.

## Repository layout

```text
Xbox-A-Jump-Confirm/
├── CMakeLists.txt
├── Makefile
├── README.md                    # Chinese README
├── README.en.md                 # English README
├── CHANGELOG.md                 # Release history
├── LICENSE                      # GPL-2.0 (exlaunch framework)
├── THIRD_PARTY_NOTICES.md
├── VERIFICATION.md              # Build and verification status
├── STEAMDECK_TESTING.md         # Steam Deck / SteamOS verification steps
├── cmake/                       # devkitPro Switch CMake tools
├── module/                      # subsdk9 link script and NPDM template
├── romfs/
│   └── xac.ini                  # Editable key map
├── src/
│   ├── lib/                     # exlaunch framework (GPL-2.0)
│   ├── nn/                      # exlaunch nn headers
│   ├── program/main.cpp         # Plugin entry point
│   └── xac/
│       ├── main_module.*        # GOT/JUMP_SLOT resolution and patching
│       ├── npad_hook.*          # GetNpadStates wrappers, config loading and installation
│       ├── ui_context.*         # TOTK 1.4.3 menu context
│       ├── ability_state.*      # TOTK 1.4.3 player ability state (VERB_USE_SPECIAL_POWER)
│       ├── input_state.*        # Pure input remapping state machine
│       ├── key_map.*            # Key-map parser and action definitions
│       └── option_setting.*     # Reading Swap Jump Controls from option.sav
├── tests/
│   ├── test_core.cpp
│   └── run_tests.sh
├── scripts/
│   └── package.sh
└── release/
    ├── Xbox A Jump Confirm/     # Folder to extract into mods
    └── Xbox-A-Jump-Confirm.zip
```

## References

- TOTKRecomp: <https://github.com/valentderah/totk-pc-recomp>
- TOTKRecomp v0.5.3 release: <https://github.com/valentderah/totk-pc-recomp/releases/tag/v0.5.3>
- MOD documentation: <https://github.com/valentderah/totk-pc-recomp/blob/main/docs/mods.md>
- Controls documentation: <https://github.com/valentderah/totk-pc-recomp/blob/main/docs/controls.md>
- exlaunch: <https://github.com/shadowninja108/exlaunch>
- Menu-offset reference: TOTKRecomp `runtime/menu_cursor.c` (MIT, partly derived from Weeping of the Empire)
