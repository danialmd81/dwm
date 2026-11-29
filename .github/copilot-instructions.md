# Copilot instructions

## Edit boundary

- Only edit files inside `my-configs/` and its child directories recursively.
- Do not edit or modify files anywhere else in this repository, including submodules, `.github/`, root configuration, and generated/build directories.
- Do not create, delete, rename, or format files outside `my-configs/` except when responding to an explicit user request that overrides this boundary.
- Read other directories for inspection, but apply all source, configuration, script, and documentation changes only under `my-configs/`.

## Repository layout

- This repository is a personal X11 desktop integration setup built around four submodules:
  - `dwm-flexipatch/` — modified `dwm` window manager.
  - `dwmblocks-async/` — asynchronous status bar.
  - `dmenu-flexipatch/` — application/menu launcher.
  - `flexipatch-finalizer/` — optional destructive tool for stripping disabled flexipatches.
- `my-configs/` contains tracked copies/snapshots of this user's local configuration and scripts, including the active dwm and dmenu configs and commands normally installed under `~/.local/bin`.
- `my-configs/` is the only writable area. Submodule contents and root files are read-only unless the user explicitly overrides this rule.

## Build and run commands

Run component Make targets from the component directory.

```sh
# dwm
make -C dwm-flexipatch clean
make -C dwm-flexipatch
sudo make -C dwm-flexipatch clean install

# dmenu
make -C dmenu-flexipatch clean
make -C dmenu-flexipatch
sudo make -C dmenu-flexipatch clean install

# dwmblocks
make -C dwmblocks-async clean
make -C dwmblocks-async
make -C dwmblocks-async DEBUG=1
sudo make -C dwmblocks-async install
```

The flexipatch Makefiles create `config.h` and `patches.h` from `config.def.h` and `patches.def.h` only when those generated files are absent. In-source `config.h` and `patches.h` are ignored by git. Preserve the existing personalized files under `my-configs/` and deliberately copy or merge changes into the corresponding submodule before rebuilding.

The first session/desktop entrypoint in this setup is `my-configs/dwm.sh`, which launches `dwm` on display `:2`. The dwm autostart script is `my-configs/dotlocal/share/dwm/autostart.sh`; it starts the desktop services, tray applications, hardware monitors, and `dwmblocks`.

There is no automated test suite or test Make target in this repository. `dmenu-flexipatch/stest` is the dmenu filename matcher utility, not a unit-test runner. For focused smoke checking:

```sh
make -C dwmblocks-async clean all
./dwmblocks-async/build/dwmblocks -d
./dmenu-flexipatch/stest -f dmenu-flexipatch/Makefile dmenu-flexipatch/dmenu.c
```

Stop or avoid running the status bar from a shell while a real dwm session owns the X display unless intentional. `dwmblocks` supports `-d` for debug output and writes status to the X root window.

There are no lint Make targets. `dwmblocks-async/.clang-format` and `.clang-tidy` provide repository formatting/lint settings; format touched C files with `clang-format -i` and run `clang-tidy` with the available compile database or explicit include flags.

## High-level architecture

- `dwm.c` is the core event loop and X integration. Event handlers are selected through an array for O(1) dispatch, and key bindings and rules are supplied mainly by `config.h`.
- Flexipatches are compile-time features: `dwm-flexipatch/patches.h` and `dmenu-flexipatch/patches.h` control `#define *_PATCH 1/0` flags, and patch implementation is selected through `#if` guards in shared `.c`/`.h` files.
- `drw.c`/`drw.h` provide font and drawing support shared by dwm and dmenu.
- `dwmblocks-async` has a separate C event pipeline:
  - `src/main.c` constructs blocks from `BLOCKS(...)` in `config.h`.
  - `src/block.c` forks and pipes each block command independently.
  - `src/watcher.c`, `src/timer.c`, and `src/signal-handler.c` poll for block completion, intervals, and external signals.
  - `src/status.c` and `src/x11.c` assemble and publish the final status.
- Status blocks in `my-configs/dotlocal/bin/statusbar/` are executable shell commands. They are listed in `dwmblocks-async/config.h` by absolute path or command name.
- dwm's `barrules` in `config.h` defines bar modules and alignment, while `BAR_STATUSCMD_PATCH` and `sigstatusbar` connect status-bar clicks to `dwmblocks` signals.
- The flexipatch finalizer is irreversible: it rewrites/removes patch code. Read and use `flexipatch-finalizer/README.md`, keep a backup, and preview with `-e` before `-r`.

## Key conventions

- Suckless components compile directly with C99 and X11 libraries; do not introduce a build framework or replace Makefiles without a specific need.
- For flexipatch changes, toggle the named patch flag and keep incompatible patch combinations in mind; patch headers document dependencies and precedence.
- For dwm configuration, put appearance, rules, layouts, commands, and key/button definitions in `config.h`, and keep the patch-selection flags in `patches.h`.
- The personalized dwm setup uses the Super/`Mod4` modifier, nine tags, `TAGKEYS(...)` for tag operations, and `SHCMD(...)` for shell commands. XF86 media/brightness keys are handled through helper scripts in `my-configs/dotlocal/bin/`.
- Window rules use the flexipatch `RULE(...)` macro and can assign tags or floating state. Bar modules are controlled by `BarRule` entries rather than ad-hoc layout code.
- Status scripts are POSIX `/bin/sh` scripts. Read click number from `BUTTON` with `$BLOCK_BUTTON` as fallback, handle a manual toggle argument when the script provides one, and use `pkill -RTMIN+<signal> dwmblocks` after state changes.
- Every dwmblocks block must have a unique positive update signal when clickable/signal-driven; the signal number in `BLOCKS(...)` must agree with the script and dwm status handling.
- The dwmblocks block format is `BLOCKS(X)`: icon, command, interval in seconds, and update signal. An interval of `0` means no periodic update.
- Use absolute personal paths only in tracked `my-configs/` or config files where this desktop environment depends on the user's home directory; do not add machine-specific state to shared C source.
- Shell scripts should emit only the text intended for the status bar or notification UI, and should degrade safely when hardware or optional services are unavailable.
- Updating submodules or upstream source changes requires separate submodule commits. Do not reset or overwrite submodule changes casually.
