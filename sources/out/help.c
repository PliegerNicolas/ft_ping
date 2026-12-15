/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   help.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 21:09:59 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"
#include "internal/cli.h"

#define SHORT_OPT_FORMATTING_CHARS 4    // "  " + "-" + ",".
#define LONG_OPT_FORMATTING_CHARS 4     // " " + "--" + " ".

#define SHORT_OPT_COL_WIDTH 6           // Including potential padding, hyphens and separators.
#define LONG_OPT_COL_WIDTH 24           // Including potential padding, hyphens and separators.
#define OPT_DESCRIPTION_COL_WIDTH 50

#define MAX_SHORT_OPT_LEN (SHORT_OPT_COL_WIDTH - SHORT_OPT_FORMATTING_CHARS)
#define MAX_LONG_OPT_LEN (LONG_OPT_COL_WIDTH - LONG_OPT_FORMATTING_CHARS)

#define MAX_WORD_WRAP_LOOKAHEAD ((int)(OPT_DESCRIPTION_COL_WIDTH * 0.25))

/* * =============================== STATIC =============================== * */

static void put_short_options(const char *short_options) {
    if (!short_options) {
        printf("%*s", SHORT_OPT_COL_WIDTH, "");
        return;
    }

    int right_padding = MAX(SHORT_OPT_COL_WIDTH - SHORT_OPT_FORMATTING_CHARS - MIN(strnlen(short_options, OPTIONS_MAX_SHORT_NAMES), MAX_SHORT_OPT_LEN), 0);
    printf("  -%.*s,%*s", MAX_SHORT_OPT_LEN, short_options, right_padding, "");
}

static void put_long_option(const char *long_option) {
    if (!long_option) {
        printf("%*s", LONG_OPT_COL_WIDTH, "");
        return;
    }

    int right_padding = MAX(LONG_OPT_COL_WIDTH - LONG_OPT_FORMATTING_CHARS - MIN(strlen(long_option), MAX_LONG_OPT_LEN), 0);
    printf(" --%.*s%*s ", MAX_LONG_OPT_LEN, long_option, right_padding, "");
}

static void put_option_description(const char *description) {
    size_t  desc_len = strlen(description);
    int     chars_to_write = 0;
    bool    unwrapping = false;

    while (desc_len > 0) {
        chars_to_write = MIN(OPT_DESCRIPTION_COL_WIDTH, desc_len);

        if (chars_to_write == OPT_DESCRIPTION_COL_WIDTH)
            chars_to_write = find_start_of_prev_word(description, chars_to_write, MAX_WORD_WRAP_LOOKAHEAD);

        int printed_chars = chars_to_write;
        while (printed_chars > 0 && description[printed_chars - 1] == ' ')
            printed_chars--;

        if (unwrapping)
            printf("%*s", SHORT_OPT_COL_WIDTH + LONG_OPT_COL_WIDTH, "");
        printf("%-.*s\n", printed_chars, description);

        description += chars_to_write;
        desc_len -= chars_to_write;
        while (desc_len > 0 && *description == ' ') {
            description++;
            desc_len--;
        }
        unwrapping = true;
    }
}

static void put_help_line(const char *short_options, const char *long_option, const char *description) {
    assert(description);
    assert(short_options || long_option);

    put_short_options(short_options);
    put_long_option(long_option);
    put_option_description(description);
}

/* * ============================== EXTERNAL ============================== * */

static char *help_intro =
    "Usage: ft_ping [OPTION...] HOST ...\n"
    "Send ICMP ECHO_REQUEST packets to network hosts.\n";
static char *help_outro =
    "Any long option specificities apply also to its corresponding short option(s).\n"
    "Options marked with (root only) are available only to superuser.\n";

void    put_help() {
    const struct option_s   *options_start = get_options();
    const struct option_s   *options_end = options_start + get_options_length();

    printf("%s\n", help_intro);
    for (const struct option_s *opt = options_start; opt < options_end; opt++) {
        const char *short_options = opt->short_names[0] ? opt->short_names : NULL;
        const char *long_options = opt->long_names[0];
        put_help_line(short_options, long_options, opt->summary);
    }
    printf("\n%s", help_outro);
}
