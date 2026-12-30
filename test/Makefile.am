EXTRA_DIST            = lib.sh conf.sh examples.sh generic.sh group.sh monitors.sh
EXTRA_DIST           += reason.sh script.sh supervisor.sh watchdogctl.sh
CLEANFILES            = *.conf *.daemon.log *.script *.args

AM_TESTS_ENVIRONMENT  = top_srcdir='$(abs_top_srcdir)';
AM_TESTS_ENVIRONMENT += top_builddir='$(abs_top_builddir)';
AM_TESTS_ENVIRONMENT += export top_srcdir top_builddir;

TESTS                 = watchdogctl.sh
TESTS                += conf.sh
TESTS                += group.sh
TESTS                += reason.sh
TESTS                += supervisor.sh
TESTS                += script.sh
TESTS                += monitors.sh
if GENERIC_PLUGIN
TESTS                += generic.sh
endif
if ENABLE_EXAMPLES
TESTS                += examples.sh
endif

# The daemon's socket and state files have fixed paths in test mode
.NOTPARALLEL:
