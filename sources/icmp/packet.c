/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   packet.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/20 22:17:26 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/22 06:24:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

static uint16_t compute_checksum(const uint8_t *hdr, size_t len) {
    assert(hdr);
    uint16_t    checksum = 0;

    for (size_t i = 0; i < len / 2; ++i) {
        uint8_t     high_byte = hdr[i * 2];
        uint8_t     low_byte = hdr[(i * 2) + 1];
        uint16_t    word16 = ((uint16_t)high_byte << 8) | low_byte;
        checksum += word16;
        checksum += (checksum < word16); // Fold carry: 1 or 0
    }

    if (len % 2 != 0) {
        uint8_t     high_byte = hdr[len - 1];
        uint8_t     low_byte = 0;
        uint16_t    last_word16 = ((uint16_t)high_byte << 8) | low_byte;
        checksum += last_word16;
        checksum += (checksum < last_word16); // Fold carry: 1 or 0
    }

    return ~checksum; // Ones' complement of the sum.
}

static struct icmphdr   build_icmp4_echo_packet(const pingctx_t *pctx, const uint16_t id, const uint16_t seq) {
    assert(pctx);

    struct icmphdr  hdr = {
        .type = ICMP_ECHO,
        .code = 0,
        .un.echo.id = htons(id),
        .un.echo.sequence = htons(seq),
        .checksum = 0,
    };

    hdr.checksum = compute_checksum((uint8_t *)&hdr, sizeof(hdr));
    return hdr;
}

static struct icmp6_hdr build_icmp6_echo_packet(const pingctx_t *pctx, const uint16_t id, const uint16_t seq) {
    assert(pctx);

    struct icmp6_hdr    hdr = {
        .icmp6_type = ICMP6_ECHO_REQUEST,
        .icmp6_code = 0,
        // .icmp6_dataun = 0, // ???
        // .icmp6_cksum = 0, // ???
    };

    (void)id;
    (void)seq;

    // hdr.icmp6_cksum = compute_checksum((uint8_t *)&hdr, sizeof(hdr));
    return hdr;
}

/* * ============================== EXTERNAL ============================== * */


icmphdr_union_t build_icmp_echo_packet(const pingctx_t *pctx, const uint16_t id, const uint16_t seq) {
    assert(pctx);
    assert(pctx->socket->ai_family == AF_INET || pctx->socket->ai_family == AF_INET6);

    icmphdr_union_t icmphdr = {0};

    switch (pctx->socket->ai_family) {
        case AF_INET:
            icmphdr.v4 = build_icmp4_echo_packet(pctx, id, seq);
            break;
        case AF_INET6:
            icmphdr.v6 = build_icmp6_echo_packet(pctx, id, seq);
            break;
        default:
            icmphdr.v4 = build_icmp4_echo_packet(pctx, id, seq);
            break;
    }

    return icmphdr;
}

void    decrypt_icmp_packet(const pingctx_t *pctx) {
    assert(pctx);
}