/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   long_word.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 21:28:17 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/cli.h"

/* * =============================== STATIC =============================== * */

static const struct option_s  *find_long_option(
    const char *target,
    size_t target_len,
    const char **matched_name,
    bool *is_ambiguous
) {
    const struct option_s   *options_start = get_options();
    const struct option_s   *options_end = options_start + get_options_length();
    const struct option_s   *match = NULL;

    *is_ambiguous = false;
    for (const struct option_s *opt = options_start; opt < options_end; opt++) {
        const char *const   *names_start = opt->long_names;
        const char *const   *names_end = names_start + OPTIONS_MAX_LONG_NAMES;

        for (const char *const *name = names_start; name < names_end && *name; name++) {
            if (strncmp(*name, target, target_len) != 0)
                continue;
            if ((*name)[target_len] == '\0') {
                *is_ambiguous = false;
                *matched_name = *name;
                return opt;
            }
            if (!match) {
                match = opt;
                *matched_name = *name;
            }
            else if (match != opt)
                *is_ambiguous = true;
        }
    }

    return *is_ambiguous ? NULL : match;
}

/* * ============================== EXTERNAL ============================== * */

int handle_long_word(
    struct config_s *cfg,
    const char *word,
    const char *next_word
) {
    assert(cfg != NULL);
    assert(word != NULL);

    const char      *long_name = word + 2;
    const size_t    long_name_len = strcspn(long_name, "=");
    const char      *inline_arg = long_name[long_name_len] == '=' ? long_name + long_name_len + 1 : NULL;
    const char      *parameter = NULL;
    const char      *matched_name = NULL;
    bool            is_ambiguous = false;

    const struct option_s   *option = find_long_option(long_name, long_name_len, &matched_name, &is_ambiguous);

    if (!option) {
        if (!is_ambiguous)
            return CLI_PARSE_NOT_FOUND;
        return cli_error_ambiguous(word);
    }

    switch (option->arg) {
        case OPT_ARG_NONE:
            if (inline_arg)
                return cli_error_long_no_arg(matched_name);
            if (option->set(cfg, NULL) < 0)
                return CLI_PARSE_INVALID_VALUE;
            break;
        case OPT_ARG_REQUIRED:
            parameter = inline_arg ? inline_arg : next_word;
            if (!parameter)
                return cli_error_long_requires_arg(matched_name);
            if (option->set(cfg, parameter) < 0)
                return CLI_PARSE_INVALID_VALUE;
            return inline_arg ? 1 : 2;
    }

    return 1;
}
