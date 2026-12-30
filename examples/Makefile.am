EXTRA_DIST      = monitor-script.sh supervisor-script.sh tempmon.sh
bin_PROGRAMS    = ex1 ex2
AM_CFLAGS       = -W -Wall -Wextra -std=gnu99
AM_CPPFLAGS     = -I$(top_srcdir)/src
LDADD           = $(top_builddir)/src/libwdog.la

ex1_SOURCES     = ex1.c
ex2_SOURCES     = ex2.c
