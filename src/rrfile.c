/* Watchdog API for reset reason, file store backend
 *
 * Copyright (C) 2012-2024  Joachim Wiberg <troglobit@gmail.com>
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include "wdt.h"
#include <stdio.h>
#include <sys/vfs.h>
#include <linux/magic.h>

static int rrenabled = 0;
static char *rrfile  = NULL;


/* A file on a RAM disk does not survive the reboot it describes */
static int is_ramdisk(const char *path)
{
	struct statfs st;

	if (statfs(path, &st))
		return 0;

	return st.f_type == TMPFS_MAGIC || st.f_type == RAMFS_MAGIC;
}

int reset_reason_init(int enabled, char *file)
{
	char dir[PATH_MAX];

	if (rrfile)
		free(rrfile);

	/* Stay away from the state of the system we are testing on */
	if (wdt_testmode())
		file = WDOG_STATE_TEST;

	if (!file) {
		const char *oldpath = _PATH_PRESERVE "/" WDOG_STATENAME;

		if (access(WDOG_STATEDIR, W_OK)) {
			if (access(oldpath, W_OK)) {
				PERROR("cannot write to %s", WDOG_STATEDIR);
				rrenabled = 0;
				rrfile = NULL;
				return -1;
			}
			rrfile = strdup(oldpath);
		} else if (is_ramdisk(WDOG_STATEDIR) && !is_ramdisk(_PATH_PRESERVE) &&
			   !access(_PATH_PRESERVE, W_OK)) {
			/* E.g., Buildroot, where /var/lib/misc is a symlink to /tmp */
			if (enabled)
				LOG("%s is a RAM disk, using %s instead", WDOG_STATEDIR, oldpath);
			rrfile = strdup(oldpath);
		} else {
			if (rename(oldpath, WDOG_STATE)) {
				if (errno == ENOENT) {
					rrfile = strdup(WDOG_STATE);
				} else {
					PERROR("failed migrating %s, will continue using it", oldpath);
					rrfile = strdup(oldpath);
				}
			} else {
				LOG("migrated %s to new path %s", oldpath, WDOG_STATE);
				rrfile = strdup(WDOG_STATE);
			}
		}
	} else
		rrfile = strdup(file);
	rrenabled = enabled;

	if (enabled && rrfile && dirnm(dir, sizeof(dir), rrfile) && is_ramdisk(dir))
		WARN("%s is on a RAM disk, reset reason and counter are lost on reboot", rrfile);

	return 0;
}

int reset_reason_set(wdog_reason_t *reason, pid_t pid)
{
	const char *state;
	FILE *fp;

	if (wdt_testmode())
		state = WDOG_STATE_TEST;
	else
		state = rrfile;

	if (!rrenabled || !rrfile) {
		DEBUG("Reset cause back-end disabled.");
		return 0;
	}

	fp = fopen(state, "w");
	if (!fp) {
		PERROR("Failed opening %s to save reset cause %s[%d]: %s",
		       state, reason->label, pid, wdog_reset_reason_str(reason));
		return 1;
	}

	DEBUG("Storing reset reason, pid %d, in %s", pid, state);
	if (wdt_fstore_reason(fp, reason, pid, 1))
		PERROR("Failed writing reset cause to disk");

	return 0;
}

int reset_reason_get(wdog_reason_t *reason, pid_t *pid)
{
	const char *state;
	FILE *fp;
	int rc;

	if (!reason)
		return errno = EINVAL;

	if (wdt_testmode())
		state = WDOG_STATE_TEST;
	else
		state = rrfile;

	/* Clear contents to handle first boot */
	memset(reason, 0, sizeof(*reason));

	if (!rrenabled || !rrfile) {
		DEBUG("Reset cause back-end disabled.");
		return 0;
	}

	fp = fopen(state, "r");
	if (!fp) {
		if (errno != ENOENT) {
			PERROR("Failed opening %s to read reset cause", state);
			return 1;
		}
		return 0;
	}

	rc = wdt_fload_reason(fp, reason, pid, 1);
	fclose(fp);

	return rc;
}

/*
 * This function takes an argument since requirements may dictate
 * that the back-end is reset to certain values, not just zero.
 *
 * In the general case, vanilla watchdogd, we always want to step
 * the reset counter.  E.g. to detect sudden power-loss.  So this
 * function is then called with all fields cleared but counter.
 */
int reset_reason_clear(wdog_reason_t *r)
{
	wdog_reason_t reason;

	memset(&reason, 0, sizeof(reason));
	if (!r)
		r = &reason;

	return reset_reason_set(r, 0);
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */
