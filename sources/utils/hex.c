/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   hex.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/09 16:12:59 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 19:21:47 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_utils.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

const char  *strchr_non_hex(const char *s) {
    if (!s)
        return NULL;
    while (*s && is_hex_char((unsigned char)*s))
        s++;
    return *s ? s : NULL;
}

void    hexstr_to_bytes(const char *hexstr, uint8_t *bytes_buffer, size_t max_bytes) {
    if (!hexstr || !bytes_buffer)
        return;

    assert(strchr_non_hex(hexstr) == NULL);

    size_t  hexstr_len = strlen(hexstr);
    size_t  bytes_to_convert = MIN(max_bytes, (hexstr_len / 2));

    size_t  i = 0;
    while (i < bytes_to_convert) {
        uint8_t high = hex_char_to_byte(hexstr[i * 2]);
        uint8_t low = hex_char_to_byte(hexstr[i * 2 + 1]);
        bytes_buffer[i] = (high << 4) | low;
        ++i;
    }

    if (hexstr_len % 2 && bytes_to_convert < max_bytes) {
        bytes_buffer[bytes_to_convert] = hex_char_to_byte(hexstr[i]) & 0x0F;
    }
}
