#!/bin/sh
# Supervisor script: decides if a failed client ends in a reset
. "$srcdir/lib.sh"

SCRIPT=$PWD/$NM.script
ARGS=$PWD/$NM.args
trap 'cleanup; rm -f "$SCRIPT" "$ARGS"' EXIT

mkscript()
{
	cat > "$SCRIPT" <<-EOF
		#!/bin/sh
		echo "\$@" > "$ARGS"
		exit $1
	EOF
	chmod +x "$SCRIPT"
	rm -f "$ARGS"
}

conf <<-EOF
	supervisor {
		enabled = true
		script  = "$SCRIPT"
	}
	reset-reason {
		enabled = true
	}
EOF

say "script handles the failure, no reset"
mkscript 0
start -f "$CONF"
"$WDCTL" test no-kick >/dev/null 2>&1
rebooted 6 && fail "reset despite script returning OK"
grep -q "^supervisor 5 [0-9]* watchdogctl" "$ARGS" || fail "script arguments: $(cat "$ARGS" 2>/dev/null)"
stop

say "script gives up, reset"
mkscript 1
start -f "$CONF"
"$WDCTL" test no-kick >/dev/null 2>&1
rebooted || fail "no reset despite script returning error"
saved "Reset reason .*: 5 - "

exit 0
