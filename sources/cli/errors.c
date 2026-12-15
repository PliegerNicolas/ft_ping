/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   errors.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 17:39:49 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/cli.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

int cli_error_unrecognized(const char *word) {
    ping_error(0, 0, "unrecognized option '%s'", word);
    return CLI_PARSE_ERROR;
}

int cli_error_invalid_short(char short_name) {
    ping_error(0, 0, "invalid option -- '%c'", short_name);
    return CLI_PARSE_ERROR;
}

int cli_error_short_requires_arg(char short_name) {
    ping_error(0, 0, "option requires an argument -- '%c'", short_name);
    return CLI_PARSE_ERROR;
}

int cli_error_long_requires_arg(const char *long_name) {
    ping_error(0, 0, "option '--%s' requires an argument", long_name);
    return CLI_PARSE_ERROR;
}

int cli_error_long_no_arg(const char *long_name) {
    ping_error(0, 0, "option '--%s' doesn't allow an argument", long_name);
    return CLI_PARSE_ERROR;
}

int cli_error_ambiguous(const char *word) {
    const char              *name = word + 2;
    const size_t            name_len = strcspn(name, "=");
    const struct option_s   *options_start = get_options();
    const struct option_s   *options_end = options_start + get_options_length();

    fprintf(stderr, "%s: option '%s' is ambiguous; possibilities:", EXECBASENAME_ALIAS, word);
    for (const struct option_s *opt = options_start; opt < options_end; opt++) {
        const char *const   *names_start = opt->long_names;
        const char *const   *names_end = names_start + OPTIONS_MAX_LONG_NAMES;

        for (const char *const *long_name = names_start; long_name < names_end && *long_name; long_name++)
            if (strncmp(*long_name, name, name_len) == 0)
                fprintf(stderr, " '--%s'", *long_name);
    }
    fputc('\n', stderr);
    return CLI_PARSE_ERROR;
}

void    cli_error_try_help(void) {
    fprintf(stderr, "Try '%s --help' or '%s --usage' for more information.\n", EXECBASENAME_ALIAS, EXECBASENAME_ALIAS);
}
