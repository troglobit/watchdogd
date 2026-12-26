/* Like dirname(), but never modifies its argument, from libite v2.7.0
 *
 * Copyright (c) 2016-2026  Joachim Wiberg <troglobit@gmail.com>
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

#include <errno.h>
#include <string.h>

/**
 * Copy the directory part of a path, without modifying the path
 * @param buf   Buffer for the directory
 * @param len   Size of @p buf, in bytes
 * @param path  Path to a file
 *
 * Like dirname(3), but never modifies @p path and never returns a
 * pointer to static memory.  The directory is what precedes the last
 * slash in @p path.  Like basenm() it does not skip a trailing slash,
 * so for "/usr/lib/" the result is "/usr/lib".
 *
 * A @p path without a slash, also @c NULL, gives ".", and the root
 * directory gives "/".
 *
 * @returns @p buf, or @c NULL with @a errno set to @c EINVAL if there
 * is no buffer, or @c ENAMETOOLONG if the directory does not fit, in
 * which case @p buf is the empty string.
 */
char *dirnm(char *buf, size_t len, const char *path)
{
	const char *dir = path;
	const char *slash;
	size_t dlen = 1;

	if (!buf || !len) {
		errno = EINVAL;
		return NULL;
	}

	slash = path ? strrchr(path, '/') : NULL;
	if (!slash)
		dir  = ".";
	else if (slash == path)
		dir  = "/";
	else
		dlen = slash - path;

	if (dlen >= len) {
		buf[0] = 0;
		errno = ENAMETOOLONG;
		return NULL;
	}

	memcpy(buf, dir, dlen);
	buf[dlen] = 0;

	return buf;
}
