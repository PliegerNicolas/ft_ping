/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   short_word.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 21:07:31 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/cli.h"

/* * =============================== STATIC =============================== * */

static const struct option_s  *find_short_option(char target) {
    const struct option_s   *options_start = get_options();
    const struct option_s   *options_end = options_start + get_options_length();

    for (const struct option_s *opt = options_start; opt < options_end; opt++) {
        const char  *names_start = opt->short_names;
        const char  *names_end = names_start + OPTIONS_MAX_SHORT_NAMES;

        for (const char *name = names_start; name < names_end && *name; name++)
            if (*name == target)
                return opt;
    }

    return NULL;
}

/* * ============================== EXTERNAL ============================== * */

int handle_short_word(
    struct config_s *cfg,
    const char *word,
    const char *next_word
) {
    assert(cfg != NULL);
    assert(word != NULL);

    const char  *short_name = NULL;
    const char  *parameter = NULL;

    for (short_name = word + 1; *short_name != '\0'; short_name++) {
        const struct option_s   *option = find_short_option(*short_name);
        const char              *rest = short_name[1] ? short_name + 1 : NULL;

        if (!option)
            return cli_error_invalid_short(*short_name);

        switch (option->arg) {
            case OPT_ARG_NONE:
                if (option->set(cfg, NULL) < 0)
                    return CLI_PARSE_INVALID_VALUE;
                break;
            case OPT_ARG_REQUIRED:
                parameter = rest ? rest : next_word;
                if (!parameter)
                    return cli_error_short_requires_arg(*short_name);
                if (option->set(cfg, parameter) < 0)
                    return CLI_PARSE_INVALID_VALUE;
                return parameter == next_word ? 2 : 1;
        }
    }

    return 1;
}
