/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   usage.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/11 20:39:18 by nplieger          #+#    #+#             */
/*   Updated: 2026/03/15 22:09:48 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

// @todo Should I keep this here or set it in header file ?
static inline const char   *posarg_type_to_string(posarg_type_t type) {
    switch (type) {
        #define X(name, str) case name: return str;
        POSARG_TYPE_LIST
        #undef X
        default:
            return "Unknown";
    }
}

#define PREFIX_SIZE ((int)(sizeof("Usage: ft_ping ") - 1)) // -1 for null terminator
#define LINE_SIZE (80 - PREFIX_SIZE)
#define MAX_WORD_WRAP_LOOKAHEAD ((int)(LINE_SIZE * 0.25))

/* * =============================== STATIC =============================== * */

static void put_usage_line(const char *line) {
    static char *prefix = "Usage: ft_ping ";
    printf("%-*s", PREFIX_SIZE, prefix);
    while (*line && isspace((unsigned char)*line))
        line++;
    printf("%.*s\n", LINE_SIZE, line);
    prefix = ""; // Only first call prints the prefix this way.
}

static void hydrate_usage_line(const char *line, bool force_print) {
    static char buffer[LINE_SIZE + 1] = {0};
    size_t      buff_len = strlen(buffer);
    size_t      chars_to_cpy = 0;

    while (line && *line) {
        chars_to_cpy = MIN(strlen(line), LINE_SIZE - buff_len);

        if (buff_len + chars_to_cpy >= LINE_SIZE) {
            put_usage_line(buffer);
            *buffer = '\0';
            buff_len = 0;
        }
        chars_to_cpy = find_start_of_prev_word(line, chars_to_cpy, MAX_WORD_WRAP_LOOKAHEAD);
        strncat(buffer + buff_len, line, chars_to_cpy);
        line += chars_to_cpy;
        buff_len += chars_to_cpy;
    }

    if (force_print) {
        put_usage_line(buffer);
        *buffer = '\0';
        buff_len = 0;
    }
}

static void put_short_options(const option_spec_t *options) {
    assert(options);

    char    option_buffer[LINE_SIZE + 1] = {0};
    size_t  handled_options = 0;

    // `hydrate_usage_line()` expects a full line and tries to split by word.
    // Here we pass it chunks so it might get split in the middle if the total short options without arguments > LINE_SIZE.
    // I know. I don't care. I'll roll with it.
    hydrate_usage_line("[-", false);
    for (size_t i = 0; i < OPTIONS_LENGTH; i++) {
        const option_spec_t *opt = &options[i];

        if (opt->short_names && opt->posarg_req == ARG_NONE) {
            hydrate_usage_line(opt->short_names, false);
            ++handled_options;
        }
    }
    hydrate_usage_line("]", false);

    // With arguments.
    for (size_t i = 0; i < OPTIONS_LENGTH; i++) {
        const option_spec_t *opt = &options[i];

        if (opt->short_names && opt->posarg_req != ARG_NONE) {
            snprintf(option_buffer, sizeof(option_buffer), " [-%s %s]", opt->short_names, posarg_type_to_string(opt->posarg_type));
            hydrate_usage_line(option_buffer, false);
            handled_options++;
        }
    }
}

static void put_long_options(const option_spec_t *options) {
    assert(options);

    char    option_buffer[LINE_SIZE + 1] = {0};
    size_t  handled_options = 0;

    // Without arguments.
    for (size_t i = 0; i < OPTIONS_LENGTH; i++) {
        const option_spec_t *opt = &options[i];

        if (opt->posarg_req != ARG_NONE)
            continue;

        for (size_t j = 0; j < OPTION_MAX_LONG_NAMES; j++) {
            if (!opt->long_names[j])
                continue;
            snprintf(option_buffer, sizeof(option_buffer), " [--%s]", opt->long_names[j]);
            hydrate_usage_line(option_buffer, false);
        }
        
        handled_options++;
    }

    // With arguments.
    for (size_t i = 0; i < OPTIONS_LENGTH; i++) {
        const option_spec_t *opt = &options[i];

        if (opt->posarg_req == ARG_NONE)
            continue;

        for (size_t j = 0; j < OPTION_MAX_LONG_NAMES && opt->long_names[j]; j++) {           
            snprintf(option_buffer, sizeof(option_buffer), " [--%s=%s]", opt->long_names[j], posarg_type_to_string(opt->posarg_type));
            hydrate_usage_line(option_buffer, false);
        }
        
        handled_options++;
    }
}

/* * ============================== EXTERNAL ============================== * */

void    put_usage() {
    const option_spec_t *options = get_options();

    put_short_options(options);
    put_long_options(options);
    hydrate_usage_line(" HOST ...", true);
}
