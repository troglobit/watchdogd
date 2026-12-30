#!/bin/sh
# Reset reason: saved by fail and reset, read back after "reboot"
. "$srcdir/lib.sh"

conf <<-EOF
	reset-reason {
		enabled = true
	}
EOF
start -f "$CONF"

say "fail without MSEC saves the reason, no reset"
ctl fail "no msec"
saved "Reset reason .*: 5 - "
saved "Label .*: no msec"

say "fail with any reset reason code"
for code in 2 3 4 5 6 7 8 9 10; do
	ctl -c $code fail "code $code"
	saved "Reset reason .*: $code - "
	saved "Label .*: code $code"
done
nok -c 99 fail

say "PID is saved, the name of the process is the label"
sleep 60 &
victim=$!
ctl -p $victim fail
saved "PID .*: $victim"
saved "Label .*: sleep"
ctl -p $victim fail "given"
saved "Label .*: given"
kill $victim

kill -0 "$PID" 2>/dev/null || fail "fail without MSEC stopped the daemon"

say "fail with MSEC resets"
ctl -c 9 fail 200 "leaking"
rebooted || fail "no reset"
saved "Reset reason .*: 9 - "

say "reason and counter are back after reboot"
restart -f "$CONF"
[ "$(ctl counter)" = "1" ] || fail "reset counter is $(ctl counter), expected 1"
ctl status | grep -q "leaking" || fail "label not in status"
ctl -j status | grep -q '"code": 9' || fail "code not in JSON status"

say "reset is a forced reset"
ctl reset 200 "by hand"
rebooted || fail "no reset"
saved "Reset reason .*: 6 - "
saved "Label .*: by hand"

say "counter is stepped for each reset"
restart -f "$CONF"
[ "$(ctl counter)" = "2" ] || fail "reset counter is $(ctl counter), expected 2"

say "clear"
ctl clear
[ "$(ctl counter)" = "0" ] || fail "reset counter not cleared"
ctl -j status | grep -q '"code": 0' || fail "reset reason not cleared in status"

say "counter starts over after clear"
ctl reset 200
rebooted || fail "no reset"
restart -f "$CONF"
[ "$(ctl counter)" = "1" ] || fail "reset counter is $(ctl counter), expected 1"

exit 0
