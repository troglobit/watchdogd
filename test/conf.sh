#!/bin/sh
# Configuration file: the sample watchdogd.conf, and a few settings
. "$srcdir/lib.sh"

say "sample watchdogd.conf"
start -f "$top_srcdir/watchdogd.conf"
grep -qi "parse error\|failed parsing" "$LOG" && fail "sample .conf does not parse"
ctl test complete-cycle
stop

for prio in 0 1 99; do
	say "supervisor priority $prio"
	conf <<-EOF
		supervisor {
			enabled  = true
			priority = $prio
		}
	EOF
	start -f "$CONF"
	ctl test complete-cycle
	stop
done

# A file that does not parse is skipped as a whole, supervisor included
for prio in -1 100; do
	say "supervisor priority $prio is refused"
	conf <<-EOF
		supervisor {
			enabled  = true
			priority = $prio
		}
	EOF
	start -f "$CONF"
	nok test complete-cycle
	stop
done

say "syntax error"
echo "supervisor {" > "$CONF"
start -f "$CONF"
nok list-clients
ctl status >/dev/null

exit 0
