/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   string.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:54:27 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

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

    if (!hex_pattern) {
        for (size_t i = 0; i < buffer_len; i++)
            buffer[i] = (uint8_t)i;
        return;
    }

    uint8_t         pattern[HEX_PATTERN_MAX_SIZE];
    const size_t    hex_pattern_len = MIN(strlen(hex_pattern), sizeof(pattern) * 2);
    const size_t    pattern_len = hexstr_to_bytearray(hex_pattern, hex_pattern_len, pattern, sizeof(pattern));

    for (size_t i = 0; i < buffer_len; i++)
        buffer[i] = pattern_len ? pattern[i % pattern_len] : 0;
}
