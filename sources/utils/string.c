/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   string.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:54:27 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/07 22:30:48 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

inline bool is_empty_str(const char *str) {
    return str && *str == '\0';
}

size_t  count_leading_chars(const char *arg, const char c, const size_t max)
{
    size_t          leading_chars = 0;

    while (arg && leading_chars < max && arg[leading_chars] == c)
        leading_chars++;
    return leading_chars;
}

/**
 * @brief Split a mutable string at the first occurence of a character.
 * @param str String to split.
 * @param c Delimiter character.
 * @note The first instance of `c` is replaced by `\0`in `str`, where the split occurs.
 * @return Pointer to the substring after `c`, or `NULL` if `c` is not found.
*/
char    *split_str_by_char(char *str, const char c) {
    if (!str)
        return NULL;

    char *found_char = strchr(str, c);
    if (!found_char)
        return NULL;

    char *second_part = found_char + 1;
    *found_char = '\0';
    return second_part;
}
