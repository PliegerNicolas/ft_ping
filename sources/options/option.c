/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   option.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 21:02:04 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 19:21:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_options.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

parsed_opt_t    parse_option(char *arg) {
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
