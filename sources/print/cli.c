/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cli.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/08 00:08:58 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 03:37:09 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    print_argument_required(const matched_opt_t matched_option) {
    assert(matched_option.type == OPT_SHORT || matched_option.type == OPT_LONG);
    assert(matched_option.name != NULL);

    switch(matched_option.type) {
        case OPT_SHORT:
            fprintf(stderr, "ping: option requires an argument -- '%c'\n", *matched_option.name);
            break;
        case OPT_LONG:
            fprintf(stderr, "ping: option '--%s' requires an argument\n", matched_option.name);
            break;
        default:
            break;
    }
    print_launch_tips();
}

void    print_unrecognized_argument(const parsed_opt_t parsed_opt) {
    assert(parsed_opt.type == OPT_SHORT || parsed_opt.type == OPT_LONG);
    assert(parsed_opt.extended_name != NULL);

    switch(parsed_opt.type) {
        case OPT_SHORT:
            fprintf(stderr, "ping: invalid option -- '%c'\n", *parsed_opt.extended_name);
            break;
        case OPT_LONG:
            fprintf(stderr, "ping: unrecognized option '--%s'\n", parsed_opt.extended_name);
            break;
        default:
            break;
    }
    print_launch_tips();
};

inline void print_invalid_value(const char *subject, const char *value, const char *err_substr)
{
    fprintf(stderr, "ping: invalid %s value (`%s' near `%s')\n", subject ? subject : "", value, err_substr);
}

inline void print_unsupported_type(const char *subject, const char *value)
{
    fprintf(stderr, "ping: unsupported %s type: %s\n", subject ? subject : "", value);
}

void    print_ambiguous_option_names(const char *ambiguous_names[], const char *option_name) {
    assert(ambiguous_names != NULL);
    assert(option_name != NULL);
    
    fprintf(stderr, "ping: option '--%s' is ambiguous;", option_name);
    fprintf(stderr, " possibilities:");
    for (size_t i = 0; ambiguous_names[i]; ++i)
        fprintf(stderr, " '--%s'", ambiguous_names[i]);
    fprintf(stderr, "\n");
    print_launch_tips();
}
