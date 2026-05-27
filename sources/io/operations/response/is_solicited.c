/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_solicited.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:11 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 21:45:09 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static solicitation_t   is_solicited_icmpVx_response(const struct response_s *self, const req_t *reference_req, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PIO(pio);

    const icmpXhdr_t    ref_icmphdr = reference_req->ops.parse_icmphdr(reference_req->map.icmp.header, reference_req->icmp_msg_length);
    const icmpXhdr_t    resp_icmphdr = self->ops.parse_icmphdr(self->map.icmp.header, self->icmp_message_length);

    // @todo: Compare target IP with response's source IP.
    // We used `connect()` so the kernel filters it for us. But it would be better to remain plateform-agnostic.

    if (self->ops.has_solicited_reply_type(self)) {
        if (self->ops.has_echo_reply_type(self)) {
            if (pio->ops.uses_icmp_unprivileged_dgram_socket(pio)) // With unprivileged dgram ICMP sockets, the kernel can overwritte the ident so we cannot reliably verify it.
                return IS_SOLICITED;
            else if (pio->ops.uses_icmp_raw_socket(pio))
                return ref_icmphdr.id == resp_icmphdr.id ? IS_SOLICITED : IS_UNSOLICITED;
        } else {
            assert(self->map.icmp.payload_start && self->map.icmp.payload_end && self->map.icmp.payload_end > self->map.icmp.error_payload.src_icmphdr);
            const size_t        embedded_icmpmsg_length = self->map.icmp.payload_end - self->map.icmp.error_payload.src_icmphdr;
            const icmpXhdr_t    embedded_icmphdr = self->ops.parse_icmphdr(self->map.icmp.error_payload.src_icmphdr, embedded_icmpmsg_length);
            
            if (pio->ops.uses_icmp_unprivileged_dgram_socket(pio)) // With unprivileged dgram ICMP sockets, the kernel can overwritte the ident so we cannot reliably verify it.
                return IS_SOLICITED_ERROR;
            else if (pio->ops.uses_icmp_raw_socket(pio))
                return ref_icmphdr.id == embedded_icmphdr.id ? IS_SOLICITED_ERROR : IS_UNSOLICITED;
        }
    }

    return IS_UNSOLICITED;
}

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
solicitation_t  is_solicited_icmpV4_response(const struct response_s *self, const req_t *reference_req, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PIO(pio);
    assert(self->ops.is_well_formed_icmphdr(self->map.icmp.header, self->icmp_message_length, NULL) == IS_WELL_FORMED);

    return is_solicited_icmpVx_response(self, reference_req, pio);
}

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
solicitation_t  is_solicited_icmpV6_response(const struct response_s *self, const req_t *reference_req, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PIO(pio);
    assert(self->ops.is_well_formed_icmphdr(self->map.icmp.header, self->icmp_message_length, NULL) == IS_WELL_FORMED);

    return is_solicited_icmpVx_response(self, reference_req, pio);
}
