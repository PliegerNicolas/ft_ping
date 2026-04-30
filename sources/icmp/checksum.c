/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   checksum.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/30 23:45:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/30 23:45:43 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @param buffer A hex character chain. */
uint16_t    compute_checksum(const uint8_t *hex_char_buffer, size_t len) {
    assert(hex_char_buffer);

    // 32-bit checksums should be enough considering max ICMP packet size.
    uint32_t        checksum = 0;
    const uint16_t  *hex_byte_buffer = (const uint16_t *)hex_char_buffer;

    while (len > 1) {
        checksum += *hex_byte_buffer++;
        len -= 2;
    }

    // Add left-over byte, if length was odd.
    if (len > 0)
        checksum += *(const uint8_t *)hex_byte_buffer;

    // Fold 32-bit sum to 16 bits.
    while (checksum >> 16)
        checksum = (checksum & 0xFFFF) + (checksum >> 16);

    return (uint16_t)(~checksum);
}
