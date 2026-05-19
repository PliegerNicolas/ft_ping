/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   icmp.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 17:40:28 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/19 11:46:56 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/**
 * @param buffer Must point to the beginning of an ICMP header
 * @param last_req_seqnum In Network Byte order. If NULL, it is factually ignored.
 * @warning Authenticity isn't checked (`id`). `Type` and `Code` isn't checked.
*/
bool    is_well_formed_icmpV4_hdr(const uint8_t *buffer, const size_t buffer_len, const uint16_t *last_req_seqnum) {
    assert(buffer);

    struct icmphdr  icmp4hdr = {0};
    const uint16_t  max_seqnum = last_req_seqnum ? *last_req_seqnum : htons((uint16_t)-1);

    if (buffer_len < sizeof(icmp4hdr))
        return false;

    if (compute_checksum(buffer, buffer_len) != 0)
        return false;

    memcpy(&icmp4hdr, buffer, sizeof(icmp4hdr));

    if (ntohs(icmp4hdr.un.echo.sequence) > ntohs(max_seqnum))
        return false;

    return true;
}

/**
 * @param buffer Must point to the beginning of an ICMP header
 * @param last_req_seqnum In Network Byte order. If NULL, it is factually ignored.
 * @warning Authenticity isn't checked (`id`). `Type` and `Code` isn't checked.
 * @warning Assumes IPv6 packets are received and sent through a socket using `ai_protocol == IPPROTO_ICMPV6`
*/
bool    is_well_formed_icmpV6_hdr(const uint8_t *buffer, const size_t buffer_len, const uint16_t *last_req_seqnum) {
    assert(buffer);

    struct icmp6_hdr    icmp6hdr = {0};
    const uint16_t      max_seqnum = last_req_seqnum ? *last_req_seqnum : htons((uint16_t)-1);

    if (buffer_len < sizeof(icmp6hdr))
        return false;

    memcpy(&icmp6hdr, buffer, sizeof(icmp6hdr));

    if (ntohs(icmp6hdr.icmp6_seq) > ntohs(max_seqnum))
        return false;

    /**
     * See [RFC 3542: Section 3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1)
     * TL;DR: We let the kernel and network stack handle the checksum calculation for incoming/outgoing ICMPv6 messages for us.
     * It does so because we use IPPROTO_ICMPV6 as the protocol when creating the socket (such as enforced by `ASSERT_PIO()`).
     * Else we would need to generate a pseudo-header using the affiliated IPv6 header and compute the checksum over it.
    */

    return true;
}

/** @param buffer Should point to the start of an ICMPv4 header and should be well formed. */
icmpXhdr_t  parse_icmpV4_hdr(const uint8_t *buffer, const size_t buffer_len) {
    assert(buffer);
    assert(is_well_formed_icmpV4_hdr(buffer, buffer_len, NULL));

    const struct icmphdr    *icmp4hdr = (const struct icmphdr *)buffer;

    return (icmpXhdr_t) {
        .version = V4,
        .type = icmp4hdr->type,
        .code = icmp4hdr->code,
        .checksum = ntohs(icmp4hdr->checksum),
        .id = ntohs(icmp4hdr->un.echo.id),
        .seqnum = ntohs(icmp4hdr->un.echo.sequence),
    };
}

/** @param buffer Should point to the start of an ICMPv6 header and should be well formed. */
icmpXhdr_t  parse_icmpV6_hdr(const uint8_t *buffer, const size_t buffer_len) {
    assert(buffer);
    assert(is_well_formed_icmpV6_hdr(buffer, buffer_len, NULL));

    const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)buffer;

    return (icmpXhdr_t) {
        .version = V6,
        .type = icmp6hdr->icmp6_type,
        .code = icmp6hdr->icmp6_code,
        .checksum = ntohs(icmp6hdr->icmp6_cksum),
        .id = ntohs(icmp6hdr->icmp6_id),
        .seqnum = ntohs(icmp6hdr->icmp6_seq),
    };
}
