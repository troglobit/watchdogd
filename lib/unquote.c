/* Strip matching quotes from a string, from libite v2.7.0
 *
 * Copyright (c) 2024-2026  Joachim Wiberg <troglobit@gmail.com>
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

#include <string.h>

/**
 * Strip matching quotes from a string
 * @param str  String to unquote, modified in place
 *
 * If @p str starts and ends with the same quote character, single or
 * double, both are removed.  Anything else is left alone, including a
 * string with only an opening quote.
 *
 * @returns Pointer to the unquoted string, inside @p str, or @c NULL
 * if @p str is @c NULL.
 */
char *unquote(char *str)
{
	size_t len;
	char q;

	if (!str)
		return NULL;

	q = str[0];
	if (q != '"' && q != '\'')
		return str;

	len = strlen(str);
	if (len < 2 || str[len - 1] != q)
		return str;

	str[len - 1] = 0;

	return str + 1;
}
