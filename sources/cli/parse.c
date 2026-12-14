/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:34:37 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/cli.h"

/* * =============================== STATIC =============================== * */

static bool is_end_of_options(const char *word) {
    assert(word != NULL);
    return strcmp(word, "--") == 0;
}

static bool is_option_word(const char *word) {
    assert(word != NULL);
    return word[0] == '-' && word[1] != '\0';
}

static bool has_long_word_prefix(const char *word) {
    assert(word != NULL);
    return strncmp(word, "--", 2) == 0;
}

/* * ============================== EXTERNAL ============================== * */

int cli_parse_args(struct config_s *cfg, int argc, char *argv[]) {
    assert(cfg != NULL);
    assert(argc >= 0);
    assert(argv != NULL);

    bool    end_of_options = false;
    int     i = 1;

    while (i < argc) {
        const char  *word = argv[i];
        const char  *next_word = argv[i + 1];
        int         consumed_words = 1;

        if (end_of_options || !is_option_word(word))
            set_cfg_host(cfg, word);
        else if (is_end_of_options(word))
            end_of_options = true;
        else if (has_long_word_prefix(word))
            consumed_words = handle_long_word(cfg, word, next_word);
        else
            consumed_words = handle_short_word(cfg, word, next_word);

        if (consumed_words < 1) {
            if (consumed_words == CLI_PARSE_INVALID_VALUE)
                return EXIT_FAILURE;
            if (consumed_words == CLI_PARSE_NOT_FOUND)
                cli_error_unrecognized(word);
            cli_error_try_help();
            return EC_USAGE;
        }
        i += consumed_words;
    }

    return EC_SUCCESS;
}
