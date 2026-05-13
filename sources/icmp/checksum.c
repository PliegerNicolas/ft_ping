/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   checksum.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/30 23:45:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/13 15:29:21 by nplieger         ###   ########.fr       */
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

bool    validate_checksum(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            return compute_checksum(icmpresp->body, icmpresp->length) == 0;
        case AF_INET6:
            /**
             * As specified in: [rfc3542#section-3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1.).
             * We do not verify the checksum as it should be handled by the Kernel. It is contained in the `IP6HDR` and computed using a `pseudo-header`.
            */
            return true;
        default:
            errno = EAFNOSUPPORT;
            return false;
    }
}