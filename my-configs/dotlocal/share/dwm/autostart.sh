#!/bin/sh

# ------------------------------------------------------------------------------
# Helper Functions
# ------------------------------------------------------------------------------
run() {
	bin_name="$(basename "$1")"
	if ! pgrep -u "$USER" -x "$bin_name" >/dev/null 2>&1; then
		"$@" &
	fi
}

wait_for_stop() {
	name="$1"
	max="${2:-50}" # default ~5s timeout
	i=0
	while pgrep -u "$USER" -x "$name" >/dev/null 2>&1; do
		i=$((i + 1))
		if [ "$i" -ge "$max" ]; then
			echo "autostart: timed out waiting for '$name' to stop" >&2
			break
		fi
		sleep 0.1
	done
}

run_script() {
	script="$1"

	if [ ! -x "$script" ]; then
		echo "autostart: script not executable: $script" >&2
		return 1
	fi

	"$script" >/dev/null 2>&1 &
}

# ------------------------------------------------------------------------------
# Provide live XSettings to GTK/X11 apps
# ------------------------------------------------------------------------------
if ! pgrep -x "xsettingsd" >/dev/null; then
	xsettingsd &
fi

# ------------------------------------------------------------------------------
# Input & Display Settings
# ------------------------------------------------------------------------------
setxkbmap -layout "us,ir" \
	-option "grp:win_space_toggle"

# Restore previous NumLock state
# Restore previous NumLock state
NUMLOCK_STATE_FILE="${XDG_STATE_HOME:-$HOME/.local/state}/numlock_state"
if [ -f "$NUMLOCK_STATE_FILE" ]; then
	STATE=$(head -n1 "$NUMLOCK_STATE_FILE" 2>/dev/null)
	case "$STATE" in
	on) numlockx on ;;
	off) numlockx off ;;
	*) numlockx on ;;
	esac
else
	numlockx on
fi

# ------------------------------------------------------------------------------
# Polkit authentication agent
# ------------------------------------------------------------------------------
for agent in \
	/usr/lib/polkit-gnome/polkit-gnome-authentication-agent-1 \
	/usr/libexec/polkit-gnome-authentication-agent-1 \
	/usr/lib/polkit-kde-authentication-agent-1 \
	/usr/bin/lxqt-policykit-agent \
	/usr/bin/lxpolkit; do
	if [ -x "$agent" ]; then
		run "$agent"
		break
	fi
done

# ------------------------------------------------------------------------------
# Audio Daemon (PipeWire)
# ------------------------------------------------------------------------------
if pgrep -u "$USER" -x "pipewire" >/dev/null 2>&1; then
	pkill -9 -u "$USER" -x "pipewire|pipewire-pulse|wireplumber" 2>/dev/null
	wait_for_stop pipewire
fi

if [ -n "$XDG_RUNTIME_DIR" ]; then
	find "$XDG_RUNTIME_DIR" -maxdepth 1 \
		\( -name 'pipewire*' -o -name 'pulse*' \) \
		-exec rm -rf {} + 2>/dev/null
fi

run pipewire

# ------------------------------------------------------------------------------
# Desktop services
# ------------------------------------------------------------------------------
run picom
run dunst

# ------------------------------------------------------------------------------
# Display Power Management (restore saved DPMS / screen-blank state)
# ------------------------------------------------------------------------------
state_file="${XDG_STATE_HOME:-$HOME/.local/state}/screen-blank"
mode="on"
if [ -r "$state_file" ]; then
	mode="$(cat "$state_file")"
fi

if [ "$mode" = "off" ]; then
	xset s off
	xset -dpms
	xset s noblank
else
	xset +dpms
	xset dpms 600 600 600
	xset s on
	xset s blank
	xset s 600 600
fi

# ------------------------------------------------------------------------------
# System tray applications
# ------------------------------------------------------------------------------
run nm-applet
run pasystray
run udiskie --tray
run blueman-applet

run copyq
run flameshot

run "$HOME/.local/bin/monitor-caps-num-lock"

run_script "$HOME/.local/bin/monitor-fan"
run_script "$HOME/.local/bin/monitor-kbd-layout"

# ------------------------------------------------------------------------------
# Applications
# ------------------------------------------------------------------------------
run /home/danial/.app/Throne/Throne -tray
run Telegram -autostart
run uget-gtk
run mailspring --background

# ------------------------------------------------------------------------------
# Status Bar
# ------------------------------------------------------------------------------
pkill -u "$USER" -x dwmblocks 2>/dev/null
wait_for_stop dwmblocks

run dwmblocks
