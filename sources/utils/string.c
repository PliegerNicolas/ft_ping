/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   string.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:54:27 by nplieger          #+#    #+#             */
/*   Updated: 2026/03/15 00:16:16 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_utils.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

bool    is_empty_str(const char *str) {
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

const char  *strnbrk(const char *s, const char *chars, size_t len) {
    if (!s || len == 0 || !chars)
        return NULL;

    for (size_t i = 0; i < len && s[i]; ++i)
        if (strchr(chars, s[i]))
            return s + i;
    return NULL;
}

const char  *strrnws(const char *s, size_t len) {
    if (!s || len == 0)
        return NULL;

    size_t  i = len;
    while (i-- > 0)
        if (isspace((unsigned char)s[i]))
            return s + i;
    return s;
}

const char  *strrnnws(const char *s, size_t len) {
    if (!s || len == 0)
        return NULL;

    size_t  i = len;
    while (i-- > 0)
        if (!isspace((unsigned char)s[i]))
            return s + i;
    return s;
}

size_t  find_start_of_prev_word(const char *str, const size_t start_idx, const size_t max_lookahead) {
    size_t scan_idx = start_idx;

    while (scan_idx > 0 && start_idx - scan_idx < max_lookahead && !isspace(str[scan_idx]))
        --scan_idx;
    return scan_idx > 0 && isspace(str[scan_idx]) ? scan_idx + 1 : start_idx;
}