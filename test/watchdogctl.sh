#!/bin/sh
# Commands that work without a .conf file and the process supervisor
. "$srcdir/lib.sh"

start -f /nonexistent

say "status and version"
ctl status | grep -q "Device" || fail "no device in status"
ctl -j status | grep -q '"device"' || fail "no device in JSON status"
ctl version >/dev/null

say "reset counter starts at zero"
[ "$(ctl counter)" = "0" ] || fail "reset counter not zero"
ctl clear

say "log levels"
for lvl in none err warn notice info debug 7; do
	ctl loglevel $lvl
done
for lvl in bogus 99 7x ""; do
	nok loglevel "$lvl"
done
ctl debug

say "disable and enable"
ctl disable
ctl enable

say "reload"
ctl reload

say "supervisor commands are refused"
nok list-clients
nok test complete-cycle

say "unknown command"
nok no-such-command

kill -0 "$PID" 2>/dev/null || fail "daemon died"
exit 0
