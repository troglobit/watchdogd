ACLOCAL_AMFLAGS     = -I m4
DISTCLEANFILES      = *~ DEADJOE semantic.cache *.gdb *.elf core core.* *.d *.sock
DISTCHECK_CONFIGURE_FLAGS = --with-systemd=$$dc_install_base/$(systemd)

confdir             = $(sysconfdir)
conf_DATA           = watchdogd.conf
dist_doc_DATA       = README.md LICENSE
EXTRA_DIST          = ChangeLog.md watchdogd.conf
DIST_SUBDIRS        = doc src man examples
SUBDIRS             = doc src man
if ENABLE_EXAMPLES
SUBDIRS            += examples
endif

if HAVE_SYSTEMD
systemd_DATA        = watchdogd.service
endif

#
# Compat hook
#
install-dev:
	@make -C src install-pkgincludeHEADERS
