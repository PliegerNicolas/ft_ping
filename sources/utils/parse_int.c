/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse_int.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/08 00:30:12 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 01:39:41 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

// /**
//  * @param s String to parse.
//  * @param out Pointer to the `int` where the value will be stored.
//  * @return `true` if the integer was parsed successfully, else `false`.
// */
// bool    parse_int(const char *s, int *out, const int max, const int min) {
//     char    *endptr;
//     long    value;

//     if (!s || !out)
//         return false;

//     errno = 0;
//     value = strtol(s, &endptr, 10);

//     if (*endptr != '\0')
//         return print_invalid_option_value(s, endptr - s), false;
    
//     if (errno == ERANGE)
//         return print_option_value_too_big(s), false;
//     if (value > max)
//         return print_option_value_too_big(s), false;
//     if (value < min)
//         return print_option_value_too_small(s), false;

//     *out = (int)value;
//     return true;
// }