/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   icmp.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 17:40:28 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 22:46:35 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/* IS WELL FORMED */

/**
 * @param icmp_msg Must point to the beginning of an ICMP header
 * @param last_req_seqnum In host byte order. If NULL, it is factually ignored.
 * @warning Authenticity isn't checked (`id`). `Type` and `Code` isn't checked.
*/
validity_t  is_well_formed_icmpV4_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_len, const uint16_t *last_req_seqnum) {
    assert(icmp_msg);

    struct icmphdr  icmp4hdr = {0};

    if (icmp_msg_len < sizeof(icmp4hdr))
        return IS_MAL_FORMED;

    if (compute_checksum(icmp_msg, icmp_msg_len) != 0)
        return IS_CORRUPTED;
        
    memcpy(&icmp4hdr, icmp_msg, sizeof(icmp4hdr));

    if (last_req_seqnum && ntohs(icmp4hdr.un.echo.sequence) > *last_req_seqnum)
        return IS_MAL_FORMED;

    return IS_WELL_FORMED;
}

/**
 * @param icmp_msg Must point to the beginning of an ICMP header
 * @param last_req_seqnum In host byte order. If NULL, it is factually ignored.
 * @warning Authenticity isn't checked (`id`). `Type` and `Code` isn't checked.
 * @warning Assumes IPv6 packets are received and sent through a socket using `ai_protocol == IPPROTO_ICMPV6`
*/
validity_t  is_well_formed_icmpV6_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_len, const uint16_t *last_req_seqnum) {
    assert(icmp_msg);

    struct icmp6_hdr    icmp6hdr = {0};

    if (icmp_msg_len < sizeof(icmp6hdr))
        return IS_MAL_FORMED;

    memcpy(&icmp6hdr, icmp_msg, sizeof(icmp6hdr));

    if (last_req_seqnum && ntohs(icmp6hdr.icmp6_seq) > *last_req_seqnum)
        return IS_MAL_FORMED;

    /**
     * See [RFC 3542: Section 3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1)
     * TL;DR: We let the kernel and network stack handle the checksum calculation for incoming/outgoing ICMPv6 messages for us.
     * It does so because we use IPPROTO_ICMPV6 as the protocol when creating the socket (such as enforced by `ASSERT_PIO()`).
     * Else we would need to generate a pseudo-header using the affiliated IPv6 header and compute the checksum over it.
    */

    return IS_WELL_FORMED;
}

/* PARSE */

/** @param icmp_msg Should point to the start of an ICMPv4 header and should be well formed. */
icmpXhdr_t  parse_icmpV4_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_length) {
    assert(icmp_msg);
    assert(icmp_msg_length >= sizeof(struct icmphdr));

    if (icmp_msg_length < sizeof(struct icmphdr))
        return (icmpXhdr_t) { .version = V4 };

    const struct icmphdr    *icmp4hdr = (const struct icmphdr *)icmp_msg;

    return (icmpXhdr_t) {
        .version = V4,
        .type = icmp4hdr->type,
        .code = icmp4hdr->code,
        .checksum = ntohs(icmp4hdr->checksum),
        .id = ntohs(icmp4hdr->un.echo.id),
        .seqnum = ntohs(icmp4hdr->un.echo.sequence),
        .size = sizeof(struct icmphdr),
    };
}

/** @param icmp_msg Should point to the start of an ICMPv6 header and should be well formed. */
icmpXhdr_t  parse_icmpV6_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_length) {
    assert(icmp_msg);
    assert(icmp_msg_length >= sizeof(struct icmp6_hdr));

    if (icmp_msg_length < sizeof(struct icmp6_hdr))
        return (icmpXhdr_t) { .version = V6 };

    const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)icmp_msg;

    return (icmpXhdr_t) {
        .version = V6,
        .type = icmp6hdr->icmp6_type,
        .code = icmp6hdr->icmp6_code,
        .checksum = ntohs(icmp6hdr->icmp6_cksum),
        .id = ntohs(icmp6hdr->icmp6_id),
        .seqnum = ntohs(icmp6hdr->icmp6_seq),
        .size = sizeof(struct icmp6_hdr),
    };
}

/** Redirects and source quenches only advise: the probe still gets its reply. */
bool    is_advisory_icmp_error(const int ai_family, const uint8_t type) {
    return ai_family == AF_INET && (type == ICMP_REDIRECT || type == ICMP_SOURCE_QUENCH);
}
