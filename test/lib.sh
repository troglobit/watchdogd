# Helpers for the tests, source this file.
#
# The daemon runs in test mode, where it never touches a watchdog device
# and exits where it otherwise would reboot.  Its socket and state files
# are then in /tmp/watchdogd, the same for all, so tests cannot run in
# parallel.

WDOGD=${top_builddir:-..}/src/watchdogd
WDCTL=${top_builddir:-..}/src/watchdogctl

NM=$(basename "$0" .sh)
DIR=/tmp/watchdogd
SOCK=$DIR/sock
STATE=$DIR/watchdogd.state
CONF=$PWD/$NM.conf
LOG=$PWD/$NM.daemon.log
PID=

say()
{
	echo "$NM: $*"
}

skip()
{
	say "SKIP, $*"
	exit 77
}

fail()
{
	say "FAIL, $*"
	if [ -f "$LOG" ]; then
		echo "---- $LOG"
		cat "$LOG"
	fi
	exit 1
}

cleanup()
{
	stop
	rm -rf "$DIR" "$CONF"
}

# Write stdin to the daemon's .conf file
conf()
{
	cat > "$CONF"
}

launch()
{
	"$WDOGD" -n -S -l debug "$@" > "$LOG" 2>&1 &
	PID=$!

	# The socket file shows up before the daemon listens on it
	for _ in $(seq 20); do
		"$WDCTL" counter >/dev/null 2>&1 && return
		kill -0 "$PID" 2>/dev/null || break
		sleep 0.5
	done

	fail "daemon did not start"
}

# Start daemon, any arguments are passed on, and wait for its socket
start()
{
	rm -rf "$DIR"
	launch "$@"
}

stop()
{
	[ -n "$PID" ] || return
	kill "$PID" 2>/dev/null
	wait "$PID" 2>/dev/null
	PID=
}

# Like start, but keep the saved reset reason, as after a reboot
restart()
{
	stop
	rm -f "$SOCK" "$DIR/status"
	launch "$@"
}

# In test mode the daemon exits where it otherwise would reboot
rebooted()
{
	for _ in $(seq ${1:-10}); do
		if ! kill -0 "$PID" 2>/dev/null; then
			wait "$PID" 2>/dev/null
			PID=
			return 0
		fi
		sleep 0.5
	done

	return 1
}

# ctl ARGS, run watchdogctl and fail the test unless it succeeds
ctl()
{
	"$WDCTL" "$@" || fail "watchdogctl $* returned $?"
}

# nok ARGS, run watchdogctl and fail the test if it succeeds
nok()
{
	if "$WDCTL" "$@" >/dev/null 2>&1; then
		fail "watchdogctl $* should have failed"
	fi
}

# saved PATTERN, check the saved reset reason
saved()
{
	grep -q "$1" "$STATE" 2>/dev/null && return
	[ -f "$STATE" ] && cat "$STATE"
	fail "expected '$1' in $STATE"
}

# logged PATTERN, wait for it to show up in the daemon log
logged()
{
	for _ in $(seq 20); do
		grep -q "$1" "$LOG" && return
		sleep 0.5
	done

	fail "expected '$1' in daemon log"
}

"$WDCTL" -h | grep -q "^Tests:" || skip "not built with CPPFLAGS=-DTEST_MODE"
trap cleanup EXIT
trap 'exit 1' INT TERM
