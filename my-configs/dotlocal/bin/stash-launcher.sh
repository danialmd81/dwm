#!/bin/sh
# Launch Stash (detached) and open it as a Chrome app window.

STASH_DIR="/home/danial/.mk/stash"
STASH_BIN="$STASH_DIR/stash-linux"
CHROME_APP_ID="oghnnjlpjdlkolmmlnjbkgbanpggjdkn"

cd "$STASH_DIR" || exit 1

# Start Stash only if it is not already running
if ! pgrep -f "$STASH_BIN" >/dev/null 2>&1; then
	nohup "$STASH_BIN" >/dev/null 2>&1 &
	# Wait up to ~15s for Stash to start listening
	i=0
	while [ $i -lt 30 ]; do
		if curl -fsS -o /dev/null http://localhost:9999/ 2>/dev/null; then
			break
		fi
		i=$((i + 1))
		sleep 0.5
	done
fi

exec /opt/google/chrome/google-chrome \
	--profile-directory=Default \
	--app-id="$CHROME_APP_ID"
