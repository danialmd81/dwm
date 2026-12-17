# Copilot instructions

## Edit boundary

- Only edit files inside `my-configs/` and its child directories recursively.
- Do not edit or modify files anywhere else in this repository, including submodules, `.github/`, root configuration, and generated/build directories.
- Do not create, delete, rename, or format files outside `my-configs/` except when responding to an explicit user request that overrides this boundary.
- Read other directories for inspection, but apply all source, configuration, script, and documentation changes only under `my-configs/`.

## Repository layout

- Four upstream submodules are kept as **read-only references**: `dwm-flexipatch/`, `dmenu-flexipatch/`, `dwmblocks-async/`, and `flexipatch-finalizer/`.
- `my-configs/` holds the user's tracked, personalized sources, which are what actually gets built and installed:
  - `my-configs/dwm-flexipatch/` and `my-configs/dmenu-flexipatch/` are **finalized** trees. `flexipatch-finalizer` was run, so there are no `*_PATCH` `#if` guards, and only enabled patch code remains in `patch/`. The tree has no `patches.h`.
  - `my-configs/patches.h` is the dwm patch-selection snapshot that was used to produce the finalized tree. It is reference/history and is not compiled.
  - `my-configs/dwmblocks-async/` is a full copy of the status bar with the personal `config.h`.
  - `my-configs/dotlocal/` mirrors user-maintained files under `~/.local/` (scripts, `share/dwm/autostart.sh`, and other assets). The same pattern applies to `dotconfig/` (`~/.config`), `dotprofile`/`dotzshrc`, and `etc/` (`/etc`).
  - `my-configs/c/` contains native helpers built by its Makefile. `monitor/` builds the single `dwm-monitor` daemon (Xlib/XKB and ACPI platform-profile events); `statusbar/` builds the multi-call `sb` binary, installed with `sb-cpu`, `sb-memory`, and `sb-netspeed` symlinks. Build outputs live in the ignored `my-configs/c/build/` directory, and `make -C my-configs/c install` installs them under `~/.local/bin/`.

## Build and run commands

Build from the `my-configs/` trees, not from the submodules:

```sh
make -C my-configs/dwm-flexipatch clean all
make -C my-configs/dmenu-flexipatch clean all
make -C my-configs/dwmblocks-async clean all          # DEBUG=1 adds -g, VERBOSE=1 shows commands
make -C my-configs/c clean all                       # Native dwm monitor and status blocks
make -C my-configs/c install                         # Install native helpers under ~/.local/bin
sudo -A make -C my-configs/dwm-flexipatch install     # PREFIX=/usr/local
```

- Build outputs (`dwm`, `*.o`, `dmenu`, `stest`, `dwmblocks-async/build/`, `c/build/`) are git-ignored, so don't commit them.
- The `config.h` file in each `my-configs` tree is tracked and edited directly. If `config.h` were missing, the Makefile would silently copy `config.def.h` over it.
- Optional dwm libraries (Xrender, yajl for IPC/`dwm-msg`, xcb, Imlib2) are toggled by uncommenting lines in `my-configs/dwm-flexipatch/config.mk`. When you re-enable a patch that needs them, uncomment the matching lines.
- Session entry points: `dwm.desktop` → `/usr/local/bin/dwm-session-launch` (logs to `$XDG_STATE_HOME/dwm/session.log`) → `dbus-run-session dwm-session` → `exec dwm`. `my-configs/dwm.sh` runs a nested test session on display `:2` via `xinit`.
- dwm's autostart patch runs `~/.local/share/dwm/autostart.sh` (`my-configs/dotlocal/share/dwm/autostart.sh`). That script starts services and tray apps, launches one `dwm-monitor` for Caps/Num Lock, keyboard-layout, and fan-profile events, and restarts `dwmblocks`.

There is no test suite or lint target. For smoke checks:

```sh
./my-configs/dwmblocks-async/build/dwmblocks -d       # debug output; avoid while a real session's dwmblocks owns the root window
my-configs/c/build/sb cpu                            # run a native status block directly
BUTTON=1 my-configs/c/build/sb cpu                   # test its click handler (cycles CPU mode)
```

`dwmblocks-async/.clang-format` and `.clang-tidy` define the C formatting and lint settings. `my-configs/*/.clangd` provides clangd flags; for dwm it uses `-include dwm.c` so that the patch `.c`/`.h` files resolve.

## High-level architecture

- **dwm**: `dwm.c` includes `patch/include.h` before `config.h` and `patch/include.c` after it. Each enabled patch therefore lives in `patch/<name>.{c,h}`, and `config.h` can reference the functions those patches define (for example `alttabstart`, `sigstatusbar`, and `draw_status2d`). The bar is composed of `BarRule` entries in `config.h`, not hard-coded layout code.
- **Status pipeline**: `dwmblocks-async` (`src/main.c` builds blocks from `BLOCKS(X)` in `config.h`; `block.c` forks and pipes each command; `watcher.c`/`timer.c`/`signal-handler.c` drive updates; `x11.c` sets the root window name). dwm renders that text with `status2d` and `dwmblocks` (the delimiter is `^s^`). A click on the status bar runs `sigstatusbar`, which signals `dwmblocks` (`STATUSBAR "dwmblocks"`). `dwmblocks` then re-runs the clicked block with `BUTTON` set.
- **Patches**: to add or remove a dwm/dmenu patch, work from the submodule's `patches.def.h`/`patch/` sources as reference. The finalized `my-configs` tree has no toggles, so you have to port the code by hand (`dwm.c`, `patch/include.{c,h}`, `config.h`) and update `my-configs/patches.h` to match.

## Key conventions

- Personal dwm config: `Mod4` (Super) modifier, nine tags with `TAGKEYS(...)`, `SHCMD(...)` for shell commands, `RULE(...)` for window rules. Alt-Tab is a customized `patch/alttab.c` (`Mod1+Tab` with `{.i = +2}`, `Mod1+Shift+Tab` with `{.i = -1}` for direction). Media and brightness XF86 keys call the `notify-vol`/`notify-bright` helpers.
- dwmblocks blocks use the form `X(icon, "/home/danial/.local/bin/statusbar/sb-*", interval, signal)`. Each block needs a unique signal, and an interval of `0` means it only updates on a signal. Native `sb-*` symlinks dispatch to `my-configs/c/statusbar/sb`; `sb cpu toggle` or a left click cycles the mode in `/tmp/dwmblocks_cpu_mode` and signals dwmblocks (CPU 7, memory 6). `sb-netspeed` has no click actions. The native monitor sends keyboard-layout refresh signal 9.
- The `dwm-monitor` daemon in `my-configs/c/monitor/` handles XKB lock-indicator and group-state events, plus `poll()` notifications for `/sys/firmware/acpi/platform_profile`; autostart launches it once. Keep X event handling and the fan-profile file descriptor in the shared event loop rather than adding separate always-running scripts. `make -C my-configs/c install` updates the installed daemon and status-block symlinks.
- Remaining status blocks under `my-configs/dotlocal/bin/statusbar/` are POSIX `/bin/sh`. Read click input from `CLICK_BUTTON="${BUTTON:-$BLOCK_BUTTON}"` where applicable. Print only the bar text, use existing icons, and check for optional tools so scripts degrade gracefully.
- Absolute `/home/danial/...` paths are expected in `my-configs` configs and scripts, but don't use them in shared C logic.
- Submodule updates need separate submodule commits. Never reset or overwrite submodule changes casually. The finalizer is destructive: back up first and preview with `-e` before using `-r`.
