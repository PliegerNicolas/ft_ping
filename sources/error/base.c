/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   base.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 17:39:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 19:21:06 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/error.h"

/* * =============================== STATIC =============================== * */

static void	ping_error_varg(int errnum, const char *format, va_list ap) {
	fflush(stdout); // Keep the error after what was already printed.
	fprintf(stderr, "%s: ", EXECBASENAME_ALIAS);
	vfprintf(stderr, format, ap);
	if (errnum)
		fprintf(stderr, ": %s\n", strerror(errnum));
	else
		fprintf(stderr, "\n");
}

static inline void	print_launch_tips() {
	fprintf(stderr, "Try '%s --help' or '%s --usage' for more information.\n", EXECBASENAME_ALIAS, EXECBASENAME_ALIAS);
}

/* * ============================== EXTERNAL ============================== * */

/**
 * @param status Exits the program immediately with given status code. Ignored if set to 0.
 *               Consider using `atexit()` to clear up heap allocated memory.
 * @param errnum Matches errno codes defined in `<errno.h>`. Ignored if set to 0.
 * @param format Typical `printf` format string. Always define it to prevent security risks.
*/
void	ping_error(int status, int errnum, const char *format, ...) {
	va_list	ap;

	va_start(ap, format);
	ping_error_varg(errnum, format, ap);
	va_end(ap);

	if (status)
		exit(status);
}

/**
 * @param status Exits the program immediately with given status code. Ignored if set to 0.
 *               Consider using `atexit()` to clear up heap allocated memory.
 * @param errnum Matches errno codes defined in `<errno.h>`. Ignored if set to 0.
 * @param format Typical `printf` format string. Always define it to prevent security risks.
*/
void	ping_error_and_usage(int status, int errnum, const char *format, ...) {
	va_list	ap;

	va_start(ap, format);
	ping_error_varg(errnum, format, ap);
	va_end(ap);

	print_launch_tips();

	if (status)
		exit(status);
}
