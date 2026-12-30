#!/bin/sh
# API socket: for owner and group only, group set with -g
. "$srcdir/lib.sh"

perm()
{
	stat -c "$1" "$SOCK"
}

say "default"
start -f /nonexistent
[ "$(perm %a)" = "660" ] || fail "socket mode is $(perm %a)"
[ "$(perm %G)" = "$(id -gn)" ] || fail "socket group is $(perm %G)"
stop

say "unknown group is not fatal"
start -f /nonexistent -g no-such-group
logged "Cannot find group no-such-group"
[ "$(perm %G)" = "$(id -gn)" ] || fail "socket group is $(perm %G)"
ctl status >/dev/null
stop

# Without root we can only give the socket to a group we are member of
grp=
for g in $(id -Gn); do
	if [ "$g" != "$(id -gn)" ]; then
		grp=$g
		break
	fi
done
[ -n "$grp" ] || skip "no other group to test with"

say "group $grp"
start -f /nonexistent -g "$grp"
[ "$(perm %a)" = "660" ] || fail "socket mode is $(perm %a)"
[ "$(perm %G)" = "$grp" ] || fail "socket group is $(perm %G)"
ctl status >/dev/null

exit 0
