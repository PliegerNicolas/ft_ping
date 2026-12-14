/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 17:39:49 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/20 21:39:32 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/options.h"

// This file proposes functions extending the capabilities of base.c
// It mainly helps me unclutter the code and keep it readable.

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/**
 * @param status Exits the program immediately with given status code. Ignored if set to 0.
 *               Consider using `atexit()` to clear up heap allocated memory.
*/
void    ping_error_options_unrecognized_argument(int status, const parsed_opt_t parsed_opt) {
    switch(parsed_opt.type) {
        case OPT_SHORT:
            ping_error_and_usage(status, 0, "invalid option -- '%c'", *parsed_opt.extended_name);
            break;
        case OPT_LONG:
            ping_error_and_usage(status, 0, "unrecognized option '--%s'", parsed_opt.extended_name);
            break;
        default:
            ping_error(EC_ERROR, 0, "unknown 'parsed_opt_t.type' in switch-case statement: %d", parsed_opt.type);
            break;
    }
}

/**
 * @param status Exits the program immediately with given status code. Ignored if set to 0.
 *               Consider using `atexit()` to clear up heap allocated memory.
*/
void    ping_error_options_argument_required(int status, const matched_opt_t matched_opt) {
    switch(matched_opt.type) {
        case OPT_SHORT:
            ping_error_and_usage(status, 0, "option requires an argument -- '%c'", *matched_opt.name);
            break;
        case OPT_LONG:
            ping_error_and_usage(status, 0, "option '--%s' requires an argument", matched_opt.name);
            break;
        default:
            ping_error(EC_ERROR, 0, "unknown 'matched_opt_t.type' in switch-case statement: %d", matched_opt.type);
            break;
    }
}

/**
 * @param status Exits the program immediately with given status code. Ignored if set to 0.
 *               Consider using `atexit()` to clear up heap allocated memory.
*/
void    ping_error_options_ambiguous_arguments(int status, const char *option_name, const char *ambiguous_names[]) {
    if (!option_name || !ambiguous_names)
        return;

    fprintf(stderr, "%s: option '--%s' is ambiguous; possibilities:", EXECBASENAME_ALIAS, option_name);
    for (size_t i = 0; ambiguous_names[i]; ++i)
        fprintf(stderr, " '--%s'", ambiguous_names[i]);
    fprintf(stderr, "\n");
	fprintf(stderr, "Try '%s --help' or '%s --usage' for more information.\n", EXECBASENAME_ALIAS, EXECBASENAME_ALIAS);

    if (status)
        exit(status);
}
