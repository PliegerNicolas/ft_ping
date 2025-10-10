/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/12 17:17:40 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/12 18:10:38 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "print.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    print_argument_required(FILE *out, const matched_opt_t matched_option) {
    assert(out);
    assert(matched_option.type == OPT_SHORT || matched_option.type == OPT_LONG);
    assert(matched_option.name);

    switch(matched_option.type) {
        case OPT_SHORT:
            fprintf(out, "ping: option requires an argument -- '%c'\n", *matched_option.name);
            break;
        case OPT_LONG:
            fprintf(out, "ping: option '--%s' requires an argument\n", matched_option.name);
            break;
        default:
            break;
    }
    print_launch_tips(out);
}

void    print_unrecognized_argument(FILE *out, const parsed_opt_t parsed_opt) {
    assert(out);
    assert(parsed_opt.type == OPT_SHORT || parsed_opt.type == OPT_LONG);
    assert(parsed_opt.extended_name);

    switch(parsed_opt.type) {
        case OPT_SHORT:
            fprintf(out, "ping: invalid option -- '%c'\n", *parsed_opt.extended_name);
            break;
        case OPT_LONG:
            fprintf(out, "ping: unrecognized option '--%s'\n", parsed_opt.extended_name);
            break;
        default:
            break;
    }
    print_launch_tips(out);
};

void    print_invalid_value(FILE *out, const char *subject, const char *value, const char *err_substr) {
    assert(out);
    fprintf(out, "ping: invalid %s value (`%s' near `%s')\n", subject ? subject : "", value, err_substr);
}

void    print_unsupported_type(FILE *out, const char *subject, const char *value) {
    assert(out);
    fprintf(out, "ping: unsupported %s type: %s\n", subject ? subject : "", value);
}

void    print_ambiguous_option_names(FILE *out, const char *ambiguous_names[], const char *option_name) {
    assert(out);
    assert(ambiguous_names);
    assert(option_name);
    
    fprintf(out, "ping: option '--%s' is ambiguous;", option_name);
    fprintf(out, " possibilities:");
    for (size_t i = 0; ambiguous_names[i]; ++i)
        fprintf(out, " '--%s'", ambiguous_names[i]);
    fprintf(out, "\n");
    print_launch_tips(out);
}
