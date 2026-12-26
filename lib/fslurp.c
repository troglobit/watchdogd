/* Read a whole file into a buffer, from libite v2.7.0
 *
 * Copyright (c) 2025-2026  Joachim Wiberg <troglobit@gmail.com>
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

#define _GNU_SOURCE		/* vasprintf() */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

/*
 * st_size is only a hint, and zero on procfs, so the read loop runs
 * until EOF rather than trusting it.  One byte extra makes the first
 * read come back short when the hint was right.
 */
static char *slurp(FILE *fp, size_t *lenp)
{
	size_t len = 0, size = BUFSIZ;
	struct stat st;
	char *buf;

	if (!fstat(fileno(fp), &st) && st.st_size > 0 && (size_t)st.st_size >= size)
		size = (size_t)st.st_size + 1;

	buf = malloc(size + 1);
	if (!buf)
		return NULL;

	while (1) {
		char *ptr;

		len += fread(&buf[len], 1, size - len, fp);
		if (len < size)
			break;		/* EOF, or error caught below */

		ptr = realloc(buf, size * 2 + 1);
		if (!ptr) {
			free(buf);
			return NULL;
		}
		buf = ptr;
		size *= 2;
	}

	if (ferror(fp)) {
		free(buf);
		return NULL;
	}

	buf[len] = 0;
	if (lenp)
		*lenp = len;

	return buf;
}

/**
 * Read a whole file into a buffer
 * @param lenp  Returns the number of bytes read, may be @c NULL
 * @param fmt   Formatted string to be composed into a file name
 *
 * Reads all of a file, also files in /proc and /sys that report their
 * size as zero.  The buffer is always NUL terminated, so text can be
 * used as a string right away.  The content may itself hold NUL bytes,
 * e.g., /proc/PID/cmdline, use @p lenp for those.
 *
 * @returns A malloc()'ed buffer the caller must free(), or @c NULL
 * with @a errno set on error.
 */
char *fslurp(size_t *lenp, const char *fmt, ...)
{
	char *buf = NULL;
	char *file;
	va_list ap;
	FILE *fp;
	int rc;

	va_start(ap, fmt);
	rc = vasprintf(&file, fmt, ap);
	va_end(ap);
	if (rc < 0)
		return NULL;

	fp = fopen(file, "r");
	free(file);
	if (fp) {
		buf = slurp(fp, lenp);
		fclose(fp);
	}

	return buf;
}
