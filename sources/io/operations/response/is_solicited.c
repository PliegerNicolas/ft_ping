/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_solicited.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:11 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/20 12:20:32 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_solicited_icmpVx_response(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);

    const icmpXhdr_t    ref_icmphdr = reference_req->ops.parse_icmphdr(reference_req->map.icmp.header, reference_req->length);

    // #ifndef NDEBUG
    // if (ref_icmphdr.version == V4)
    //     assert(is_well_formed_icmpV4_hdr(self->map.icmp.header, self->icmp_message_length, &ref_icmphdr.seqnum));
    // else
    //     assert(is_well_formed_icmpV6_hdr(self->map.icmp.header, self->icmp_message_length, &ref_icmphdr.seqnum));
    // #endif

    const icmpXhdr_t    resp_icmphdr = self->ops.parse_icmphdr(self->map.icmp.header, self->icmp_message_length);

    if (self->ops.is_echo_reply(self)) {
        return ref_icmphdr.id == resp_icmphdr.id;
    } else {
        // We most probably have a truncated embedded ICMP message.
        // The responsability of authenticity verification is handled in layer 3 (IPHDR).
        const size_t        embedded_icmpmsg_length = self->map.icmp.payload_end - self->map.icmp.error_payload.src_icmphdr;
        const icmpXhdr_t    embedded_src_icmphdr = self->ops.parse_icmphdr(self->map.icmp.error_payload.src_icmphdr, embedded_icmpmsg_length);

        if (ref_icmphdr.id != embedded_src_icmphdr.id)
            return false;
        return resp_icmphdr.type == ICMP_TIME_EXCEEDED || resp_icmphdr.type == ICMP_DEST_UNREACH;
    }
}
