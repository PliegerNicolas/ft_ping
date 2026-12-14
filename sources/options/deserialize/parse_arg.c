/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse_arg.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/13 23:45:33 by nplieger          #+#    #+#             */
/*   Updated: 2026/01/13 23:45:56 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/options.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

parsed_opt_t    parse_arg(char *arg) {
    parsed_opt_t    parsed_option = { .extended_name = NULL, .type = OPT_UNKNOWN };

    if (!arg)
        return parsed_option;
    
    const size_t    leading_dashes_count = count_leading_chars(arg, '-', 2);
    char            *option_name = arg + leading_dashes_count;

    switch (leading_dashes_count) {
        case 1:
            parsed_option.extended_name = option_name;
            parsed_option.type = OPT_SHORT;
            break;
        case 2:
            parsed_option.extended_name = option_name;
            parsed_option.type = is_empty_str(option_name) ? OPT_END_OF_OPTIONS : OPT_LONG;
            break;
        default:
            break;
    }

    return parsed_option;
}
