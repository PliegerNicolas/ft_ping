/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   pick_option.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 21:28:17 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/12 18:04:12 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "options.h"

/* * =============================== STATIC =============================== * */

static inline const char    *extract_posarg_from_extended_short_opt_name(const char *short_option_name) {
    return *(short_option_name + 1) != '\0' ? short_option_name + 1 : NULL;
}

/** @warning Splits long_option_name by replacing '=' with a '\0'. */
static inline const char    *extract_posarg_from_extended_long_opt_name(char *long_option_name) {
    return split_str_by_char(long_option_name, '=');
}

/* * ============================== EXTERNAL ============================== * */

picked_option_spec_t    pick_short_option_spec(const option_spec_t option_specs[], const char *extended_short_opt_name) {
    picked_option_spec_t    picked_opt_spec = {0};

    if (!extended_short_opt_name || !*extended_short_opt_name)
        return picked_opt_spec;

    const char  *extracted_posarg = extract_posarg_from_extended_short_opt_name(extended_short_opt_name);
    const char  target_short_opt_name = *extended_short_opt_name;

    for (int i = 0; i < OPTIONS_LENGTH; ++i) {
        const char  *available_short_names = option_specs[i].short_names;
        if (!available_short_names)
            continue;
        const char  *matched_short_name = strchr(available_short_names, target_short_opt_name);
        if (!matched_short_name)
            continue;
        picked_opt_spec = (picked_option_spec_t) {
            .option_spec = &option_specs[i],
            .matched_option_name = matched_short_name,
            .type = OPT_SHORT,
            .extracted_posarg = (posarg_t) {
                .arg = extracted_posarg,
                .requirement = option_specs[i].posarg_req,
            },
        };
    }

    // Error and exit on ambiguous matches.

    return picked_opt_spec;
}

picked_option_spec_t    pick_long_option_spec(const option_spec_t option_specs[], char *extended_long_opt_name) {
    picked_option_spec_t    picked_opt_spec = {0};

    if (!extended_long_opt_name || !*extended_long_opt_name)
        return picked_opt_spec;

    const char      *extracted_posarg = extract_posarg_from_extended_long_opt_name(extended_long_opt_name);
    const char      *target_long_opt_name = extended_long_opt_name;
    const size_t    target_long_opt_name_length = strlen(target_long_opt_name);

    const char      *ambiguous_opt_names[OPTIONS_LENGTH] = {0};
    size_t          total_ambiguous_opt_names = 0;

    for (int i = 0; i < OPTIONS_LENGTH; ++i) {
        for (int j = 0; j < OPTION_MAX_LONG_NAMES; ++j) {
            const char  *available_long_name = option_specs[i].long_names[j];
            if (!available_long_name)
                continue;
            if (strncmp(available_long_name, target_long_opt_name, target_long_opt_name_length) != 0)
                continue;
            const char  *matched_long_name = available_long_name;
            ambiguous_opt_names[total_ambiguous_opt_names++] = matched_long_name;
            picked_opt_spec = (picked_option_spec_t) {
                .option_spec = &option_specs[i],
                .matched_option_name = matched_long_name,
                .extracted_posarg = (posarg_t) {
                    .arg = extracted_posarg,
                    .requirement = option_specs[i].posarg_req,
                },
                .type = OPT_LONG,
            };
        }
    }

    if (total_ambiguous_opt_names > 1) {
        print_ambiguous_option_names(stderr, ambiguous_opt_names, extended_long_opt_name);
        exit(EX_USAGE);
    }

    return picked_opt_spec;
}
