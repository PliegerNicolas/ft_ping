/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   string.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:54:27 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/15 21:45:07 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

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

void    fill_buffer_with_hex_pattern(uint8_t *buffer, const size_t buffer_len, const char *hex_pattern) {
    assert(buffer);

    if (buffer_len == 0)
        return;

    uint8_t *buffer_cursor = buffer;
    size_t  leftover_bytes = buffer_len;
    
    if (hex_pattern) {
        const size_t    hex_pattern_len = strlen(hex_pattern);
        while (leftover_bytes > 0) {
            const size_t    expected_hex_chars = MIN(leftover_bytes * 2, hex_pattern_len);
            const size_t    written_bytes = hexstr_to_bytearray(hex_pattern, expected_hex_chars, buffer_cursor, leftover_bytes);

            if (written_bytes == 0) {
                memset(buffer_cursor, 0, leftover_bytes);
                break;
            }

            leftover_bytes -= written_bytes;
            buffer_cursor += written_bytes;
        }
    } else {
        const size_t byte_maximum_value = UINT8_MAX + 1;
        while (leftover_bytes > 0)
            for (size_t i = 0; i < byte_maximum_value && leftover_bytes > 0; i++, leftover_bytes--)
                *buffer_cursor++ = (uint8_t)i;
    }
}
