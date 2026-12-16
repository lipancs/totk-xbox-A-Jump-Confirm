# Third-party notices

## exlaunch

The files under `src/lib/`, `src/nn/`, `src/program/setting.hpp`, `src/common.hpp`,
`src/types.h` and the related build/link files are from the **exlaunch** framework and its
**totk-exlaunch** template:

- exlaunch: <https://github.com/shadowninja108/exlaunch>
- totk-exlaunch template: <https://github.com/whaleymar/totk-exlaunch>

exlaunch is distributed under the GNU General Public License, version 2. The copy in this
repository keeps its original headers and `LICENSE` file. This MOD as a whole is therefore
distributed under GPL-2.0.

Local changes to the exlaunch framework:

- `src/lib/util/typed_storage.hpp`: `ConstructAt` constructs the mutable type in the storage so
  GCC 15's libstdc++ accepts `TypedStorage<const RwPages>`. Upstream exlaunch fails to build
  there with devkitA64 GCC 15.
- `module/subsdk9.specs.template`: the three SDK imports this MOD uses
  (`nn::hid::GetNpadStates` for full-key and handheld, and `nn::oe::GetDisplayVersion`) are
  allowed to remain undefined so they become the plugin's own dynamic imports.

## TOTKRecomp menu offsets

The TotK 1.4.3 screen/focus offsets and the UI-state approach in `src/xac/ui_context.cpp`
were written with reference to TOTKRecomp's `runtime/menu_cursor.c`:

- TOTKRecomp: <https://github.com/valentderah/totk-pc-recomp>
- License: MIT, Copyright (c) 2026 Valiantsin Dzerakh
- `menu_cursor.c` notes that parts of its menu-cursor logic come from
  Weeping of the Empire (`engine/runtime/totk_menu_cursor.cpp`), MIT,
  Copyright (c) 2026 daniel-madrid-07.

No TOTKRecomp runtime code is compiled into this plugin; only the documented game layout
offsets were used. The plugin's GOT/JUMP_SLOT lookup reads the loaded game module's own
dynamic tables at runtime.

## TOTKRecomp documentation

The plugin loading mechanism, `exefs/subsdk<N>` placement and the Xbox pad layout were
checked against TOTKRecomp v0.5.3's `docs/mods.md`, `docs/controls.md` and source
(`runtime/input_map.c`, `runtime/input.c`, `runtime/ov_input.c`).
