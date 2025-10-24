/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   checksum.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/23 06:13:09 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 02:27:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

// TODO: check

/** @note cf. https://en.wikipedia.org/wiki/Ones%27_complement */
uint16_t    compute_checksum(const uint8_t *buffer, size_t len) {
    assert(buffer);
    uint16_t    checksum = 0;

    for (size_t i = 0; (i + 1) < len; i += 2) {
        uint8_t     high_byte = buffer[i];
        uint8_t     low_byte = buffer[i + 1];
        uint16_t    word16 = ((uint16_t)high_byte << 8) | low_byte;
        checksum += word16;
        checksum += (checksum < word16); // Fold carry: 1 or 0
    }

    if (len % 2 != 0) {
        uint8_t     high_byte = buffer[len - 1];
        uint8_t     low_byte = 0;
        uint16_t    last_word16 = ((uint16_t)high_byte << 8) | low_byte;
        checksum += last_word16;
        checksum += (checksum < last_word16); // Fold carry: 1 or 0
    }

    // TODO: fold at the end

    return ~checksum;
}

/* * ============================== EXTERNAL ============================== * */