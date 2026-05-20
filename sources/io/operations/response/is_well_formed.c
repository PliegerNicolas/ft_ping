/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_well_formed.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:13 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/20 12:25:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* BASE SANITY CHECK */

static inline bool  has_all_mandatory_fields(const struct response_s *self) {
    ASSERT_RESPONSE(self);
    return self->buffer && self->map.icmp.header;
}

static inline bool  has_valid_lengths(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    if (self->icmp_message_length < ICMP_MIN_MESSAGE_SIZE || self->icmp_message_length > ICMP_MAX_MESSAGE_SIZE)
        return false;
    if (self->ip_packet_length < self->icmp_message_length)
        return false;
    if (self->ip_packet_length < IP_MIN_PACKET_SIZE || self->ip_packet_length > IP_MAX_PACKET_SIZE)
        return false;

    if (self->map.ip.header && self->icmp_message_length == self->ip_packet_length)
        return false;

    return true;
}

static inline bool  has_payload(const struct response_s *self) {
    ASSERT_RESPONSE(self);
    return self->map.icmp.payload_start && self->map.icmp.payload_end && (self->map.icmp.payload_end > self->map.icmp.payload_start);
}

static bool is_well_formed_base_response(const struct response_s *self) {
    ASSERT_RESPONSE(self);
    assert(has_all_mandatory_fields(self));
    assert(has_valid_lengths(self));

    if (!has_all_mandatory_fields(self))
        return false;
    if (!has_valid_lengths(self))
        return false;

    if ((bool)self->map.icmp.payload_start != (bool)self->map.icmp.payload_end)
        return false;
    if (!has_payload(self)) {
        if (memcmp(&self->map.icmp.success_payload, &(typeof(self->map.icmp.success_payload)){0}, sizeof(self->map.icmp.success_payload)) != 0)
            return false;
        if (memcmp(&self->map.icmp.error_payload, &(typeof(self->map.icmp.error_payload)){0}, sizeof(self->map.icmp.error_payload)) != 0)
            return false;
    }

    return true;
}

/* PAYLOAD */

static bool is_well_formed_icmpVx_echo_reply_payload(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    assert(self->ops.is_echo_reply(self));

    if (!self->ops.is_echo_reply(self))
        return false;

    const bool  reference_req_has_payload = reference_req->map.icmp.payload_start && reference_req->map.icmp.payload_end && (reference_req->map.icmp.payload_end > reference_req->map.icmp.payload_start);
    const bool  resp_has_payload = has_payload(self);

    // Verify payload presence concordance.
    if (!reference_req_has_payload && !resp_has_payload)
        return true;
    if (reference_req_has_payload != resp_has_payload)
        return false;
    
    // Verify pointer presence concordance.
    if ((bool)self->map.icmp.success_payload.timespec != (bool)reference_req->map.icmp.payload_timespec)
        return false;
    if ((bool)self->map.icmp.success_payload.pattern != (bool)reference_req->map.icmp.payload_pattern)
        return false;

    // Verify payload's content.
    if (self->map.icmp.success_payload.timespec) {
        struct timespec resp_timespec, max_timespec;
        memcpy(&resp_timespec, self->map.icmp.success_payload.timespec, sizeof(resp_timespec));
        memcpy(&max_timespec, reference_req->map.icmp.payload_timespec, sizeof(max_timespec));
        if (timespec_cmp(resp_timespec, TIMESPEC_ZERO) <= 0 || timespec_cmp(resp_timespec, max_timespec) > 0)
            return false;
    }

    if (self->map.icmp.success_payload.pattern) {
        const size_t    resp_payload_pattern_size = self->map.icmp.payload_end - self->map.icmp.success_payload.pattern;
        const size_t    reference_req_payload_pattern_size = reference_req->map.icmp.payload_end - reference_req->map.icmp.payload_pattern;

        if (resp_payload_pattern_size != reference_req_payload_pattern_size)
            return false;

        const size_t    common_payload_pattern_size = resp_payload_pattern_size;
        if (memcmp(self->map.icmp.success_payload.pattern, reference_req->map.icmp.payload_pattern, common_payload_pattern_size) != 0)
            return false;
    }

    return true;
}

static bool is_well_formed_icmpVx_error_payload(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    assert(!self->ops.is_echo_reply(self));

    if (self->ops.is_echo_reply(self))
        return false;

    // We most probably have a truncated embedded ICMP message.
    // Checksum of the embedded packet is impossible.

    // Payload is mandatory on ICMP error messages.
    // It should contain at least the original IP header and 8 bytes of the original payload (which usually includes the ICMP header of the original request).
    if (!has_payload(self))
        return false;

    // TODO: Verify source iphdr
    // TODO: Compare source ICMP messages for available length.

    return true;
}

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_well_formed_ipV4_response(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);

    if (!is_well_formed_base_response(self))
        return false;

    const uint16_t  last_sent_seqnum = reference_req->ops.parse_icmphdr(reference_req->map.icmp.header, reference_req->length).seqnum;
    if (!is_well_formed_icmpV4_hdr(self->map.icmp.header, self->icmp_message_length, &last_sent_seqnum))
        return false;

    if (self->ops.is_echo_reply(self))
        return is_well_formed_icmpVx_echo_reply_payload(self, reference_req);
    else
        return is_well_formed_icmpVx_error_payload(self, reference_req);
}

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_well_formed_ipV6_response(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);

    if (!is_well_formed_base_response(self))
        return false;

    const uint16_t  last_sent_seqnum = reference_req->ops.parse_icmphdr(reference_req->map.icmp.header, reference_req->length).seqnum;
    if (!is_well_formed_icmpV6_hdr(self->map.icmp.header, self->icmp_message_length, &last_sent_seqnum))
        return false;

    if (self->ops.is_echo_reply(self))
        return is_well_formed_icmpVx_echo_reply_payload(self, reference_req);
    else
        return is_well_formed_icmpVx_error_payload(self, reference_req);
}