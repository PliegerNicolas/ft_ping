/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   upsert.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:24 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 23:17:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    upsert_icmpV4_request(struct request_s *self) {
    ASSERT_REQUEST(self);

    struct icmphdr  *icmp4hdr = (struct icmphdr*)self->map.icmp.header;

    // 1. Increment seqnum.
    self->upsert_count++;
    icmp4hdr->un.echo.sequence = htons(ntohs(icmp4hdr->un.echo.sequence) + 1);

    // 2. Update payload timespec if set.
    if (self->map.icmp.payload_timespec) {
        const struct timespec   now = timespec_now();
        memcpy(self->map.icmp.payload_timespec, &now, sizeof(now));
    }

    // 3. Recompute checksum.
    const size_t    icmp_message_length = self->map.icmp.payload_end - self->map.icmp.header;

    icmp4hdr->checksum = 0;
    icmp4hdr->checksum = compute_checksum(self->map.icmp.header, icmp_message_length);
}

/** @warning Assumes IPv6 packets are received and sent through a socket using `ai_protocol == IPPROTO_ICMPV6` */
void    upsert_icmpV6_request(struct request_s *self) {
    ASSERT_REQUEST(self);

    struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr*)self->map.icmp.header;

    // 1. Increment seqnum.
    self->upsert_count++;
    icmp6hdr->icmp6_seq = htons(ntohs(icmp6hdr->icmp6_seq) + 1);

    // 2. Update payload timespec if set.
    if (self->map.icmp.payload_timespec) {
        const struct timespec   now = timespec_now();
        memcpy(self->map.icmp.payload_timespec, &now, sizeof(now));
    }

    // 3. Recompute checksum.
    icmp6hdr->icmp6_cksum = 0;
    /**
     * See [RFC 3542: Section 3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1)
     * TL;DR: We let the kernel and network stack handle the checksum calculation for incoming/outgoing ICMPv6 messages for us.
     * It does so because we use IPPROTO_ICMPV6 as the protocol when creating the socket (such as enforced by `ASSERT_PIO()`).
     * Else we would need to generate a pseudo-header using the affiliated IPv6 header and compute the checksum over it.
    */
}
