#!/bin/sh
# System monitors: all enabled, at levels a sane system does not reach
. "$srcdir/lib.sh"

conf <<-EOF
	filenr {
		enabled  = true
		interval = 1
		warning  = 0.98
		critical = 0.99
	}
	loadavg {
		enabled  = true
		interval = 1
		warning  = 1000.0
		critical = 2000.0
	}
	meminfo {
		enabled  = true
		interval = 1
		warning  = 0.999
		critical = 0.9999
	}
	pressure {
		enabled  = true
		interval = 1
		warning  = 90.0
		critical = 99.0
	}
	fsmon /tmp {
		enabled  = true
		interval = 1
		warning  = 0.999
		critical = 0.9999
	}
	tempmon /no/such/sensor {
		enabled  = true
		interval = 1
		warning  = 0.9
		critical = 0.95
	}
EOF

say "start with all monitors"
start -f "$CONF"
grep -qi "parse error\|failed parsing" "$LOG" && fail ".conf does not parse"

say "let them run a few rounds"
rebooted 8 && fail "a monitor caused a reset"

say "reload"
ctl reload
ctl reload
rebooted 4 && fail "reload caused a reset"
ctl status >/dev/null

exit 0
