/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   hex.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/09 16:12:59 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/20 10:03:13 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

const char  *strchr_non_hex(const char *s) {
    if (!s)
        return NULL;
    while (*s && is_hex_char((unsigned char)*s))
        s++;
    return *s ? s : NULL;
}

/**
 * @brief Converts an ASCII char to it's uint8_t equivalent.
 * @return `uint8_t` value ([0;15]) where only the 4 least significant bits are populated.
*/
uint8_t hex_char_to_byte(const int c) {
    assert(is_hex_char(c));
    // objective: map ([48;57] || [97;102]) to [0; 15]
    const int       lower = to_lower(c);
    const int       is_letter = !is_digit_char(c);
    const uint8_t   byte = (lower - '0') - is_letter * ('a' - '0' - 10);
    return byte & 0x0F;
}

size_t  bytearray_to_hexstr(const uint8_t *bytes, const size_t bytes_len, char *hex_str_buffer, const size_t hex_str_buffer_len) {
    static const char   *hex_base = "0123456789abcdef";

    if (!bytes || !hex_str_buffer)
        return 0;
    else if (bytes_len * 2 + 1 > hex_str_buffer_len)
        return (errno = ERANGE), 0;

    for (size_t i = 0; i < bytes_len; i++) {
        const size_t offset = i * 2;
        hex_str_buffer[offset] = hex_base[bytes[i] >> 4];
        hex_str_buffer[offset + 1] = hex_base[bytes[i] & 0x0F];
    }
    hex_str_buffer[bytes_len * 2] = '\0';
    return bytes_len * 2;
}

size_t  hexstr_to_bytearray(const char *hex_str, const size_t hex_str_len, uint8_t *bytes_buffer, const size_t bytes_buffer_len) {
    if (!hex_str || !bytes_buffer)
        return 0;
    else if ((hex_str_len + 1) / 2 > bytes_buffer_len)
        return (errno = ERANGE), 0;
    else if (strchr_non_hex(hex_str))
        return (errno = EINVAL), 0;

    size_t i = 0;
    for (; i < hex_str_len / 2; i++)
        bytes_buffer[i] = (hex_char_to_byte(hex_str[i * 2]) << 4) | hex_char_to_byte(hex_str[i * 2 + 1]);
    if (hex_str_len % 2 != 0)
        bytes_buffer[i++] = hex_char_to_byte(hex_str[hex_str_len - 1]) << 4;
    return i;
}

void    dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size) {
    if (!buffer || buffer_len == 0)
        return;

    for (size_t i = 0; i < buffer_len; i++) {
        printf("%02x", buffer[i]);
        if (group_size && (i + 1) % group_size == 0 && (i + 1) < buffer_len)
            printf(" ");
    }
    printf("\n");
}
