#!/bin/sh
# Generic script monitor: exit code of the script against the levels
. "$srcdir/lib.sh"

SCRIPT=$PWD/$NM.script
trap 'cleanup; rm -f "$SCRIPT"' EXIT

mkscript()
{
	printf '#!/bin/sh\nexit %d\n' "$1" > "$SCRIPT"
	chmod +x "$SCRIPT"
}

conf <<-EOF
	reset-reason {
		enabled = true
	}
	generic "$SCRIPT" {
		enabled  = true
		interval = 1
		timeout  = 5
		warning  = 1
		critical = 2
	}
EOF

say "script returns OK"
mkscript 0
start -f "$CONF"
rebooted 6 && fail "reset despite script returning OK"
stop

say "script returns warning"
mkscript 1
start -f "$CONF"
logged "Monitor script returned warning: 1"
kill -0 "$PID" 2>/dev/null || fail "reset on warning"
stop

say "script returns critical"
mkscript 2
start -f "$CONF"
rebooted || fail "no reset on critical"
logged "Monitor script returned critical: 2"
saved "Reset reason .*: 6 - "
saved "Label .*: watchdogd:generic"

say "script hangs"
printf '#!/bin/sh\nexec sleep 10\n' > "$SCRIPT"
start -f "$CONF"
rebooted || fail "no reset when script hangs"
logged "Timeout reached, script .* is still running"

say "script runs longer than timeout"
conf <<-EOF
	generic "$SCRIPT" {
		enabled  = true
		interval = 3
		timeout  = 1
		warning  = 1
		critical = 2
	}
EOF
start -f "$CONF"
rebooted || fail "no reset when script runs too long"
logged "Monitor script PID .* still running after 1 sec"

exit 0
