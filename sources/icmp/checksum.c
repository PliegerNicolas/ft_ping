/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   checksum.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/23 06:13:09 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 02:21:53 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/**
 * @note see: https://en.wikipedia.org/wiki/Ones%27_complement
 * @note see: https://www.youtube.com/watch?v=D4W8Gox6Nlc
*/
uint16_t    compute_checksum(const uint8_t *buffer, size_t len) {
    assert(buffer);

    // `uint32_t`is used to preserve overflown bits and fold them back in the sum.
    // Only the 16 lower bits will get returned.
    uint32_t    checksum = 0;
    uint8_t     high_byte, low_byte;

    for (size_t i = 0; (i + 1) < len; i += 2) {
        high_byte = buffer[i];
        low_byte = buffer[i + 1];
        checksum += ((uint16_t)high_byte << 8) | low_byte;
        checksum = (checksum & 0xFFFF) + (checksum >> 16);
    }

    if (len & 1) { // Is odd thus not 0.
        high_byte = buffer[len - 1];
        checksum += ((uint16_t)high_byte << 8) | 0x00;
        checksum = (checksum & 0xFFFF) + (checksum >> 16);
    }

    return ~((uint16_t)checksum);
}

/* * ============================== EXTERNAL ============================== * */