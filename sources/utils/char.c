/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   char.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/09 16:24:48 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 01:07:52 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_utils.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

bool    is_digit_char(const int c) {
    return ((unsigned)(c - '0')) < 10;
}

bool    is_alpha_char(const int c) {
    return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z'));
}

int to_lower(const int c) {
    return c | (1 << 5);
}

bool    is_hex_char(const int c) {
    return is_digit_char(c) || ((unsigned)(c | (1 << 5)) - 'a') < 6;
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
