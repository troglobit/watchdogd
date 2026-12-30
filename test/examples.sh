#!/bin/sh
# The libwdog example client, takes about 40 seconds
. "$srcdir/lib.sh"

EX1=$top_builddir/examples/ex1

say "no daemon, client fails"
rm -rf "$DIR"
"$EX1" && fail "ex1 found a daemon"

conf <<-EOF
	supervisor {
		enabled = true
	}
EOF
start -f "$CONF"

say "subscribe, kick, disable and enable, unsubscribe"
timeout 60 "$EX1" || fail "ex1 returned $?"
kill -0 "$PID" 2>/dev/null || fail "daemon died"

exit 0
