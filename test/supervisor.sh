#!/bin/sh
# Process supervisor: subscribe, kick, unsubscribe, and missed deadlines
. "$srcdir/lib.sh"

conf <<-EOF
	supervisor {
		enabled = true
	}
	reset-reason {
		enabled = true
	}
EOF

say "well behaved client"
start -f "$CONF"
ctl test complete-cycle
ctl test premature-trigger
ctl list-clients >/dev/null

say "client shows up in list-clients"
"$WDCTL" test disable-enable &
client=$!
sleep 1
ctl list-clients | grep -q watchdogctl || fail "client not listed"
ctl -j list-clients | grep -q '"label": "watchdogctl"' || fail "client not in JSON"
wait $client || fail "disable-enable returned $?"
stop

# Each of these ends in a reset, and the reason says what the client did
for t in "no-kick:5" "false-ack:3" "failed-kick:3" "false-unsubscribe:4"; do
	name=${t%%:*}
	code=${t#*:}

	say "$name"
	start -f "$CONF"
	"$WDCTL" test "$name" >/dev/null 2>&1
	rebooted || fail "$name did not cause a reset"
	saved "Reset reason .*: $code - "
	saved "Label .*: watchdogctl"
done

exit 0
