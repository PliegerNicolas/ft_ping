/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_well_formed.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:13 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 22:50:20 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* BASE SANITY CHECK */

static inline bool  has_all_mandatory_fields(const struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);
    return self->buffer && self->map.icmp.header;
}

static inline bool  has_valid_lengths(const struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);

    if (self->icmp_message_length < ICMP_MIN_MESSAGE_SIZE || self->icmp_message_length > ICMP_MAX_MESSAGE_SIZE)
        return false;
    if (self->ip_packet_length < self->icmp_message_length || self->ip_packet_length > IP_MAX_PACKET_SIZE)
        return false;

    if (self->map.ip.header) {
        if (self->icmp_message_length == self->ip_packet_length)
            return false;
    } else {
        if (self->icmp_message_length != self->ip_packet_length)
            return false;
    }

    return true;
}

static inline bool  has_payload(const struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);
    return self->map.icmp.payload_start && self->map.icmp.payload_end && (self->map.icmp.payload_end > self->map.icmp.payload_start);
}

/** @note Runs on untrusted packets: it checks, never asserts. */
static validity_t   is_well_formed_base_response(const struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);

    if (!has_all_mandatory_fields(self))
        return IS_MAL_FORMED;
    if (!has_valid_lengths(self))
        return IS_MAL_FORMED;

    if ((bool)self->map.icmp.payload_start != (bool)self->map.icmp.payload_end)
        return IS_MAL_FORMED;
    if (!has_payload(self)) {
        if (memcmp(&self->map.icmp.success_payload, &(typeof(self->map.icmp.success_payload)){0}, sizeof(self->map.icmp.success_payload)) != 0)
            return IS_MAL_FORMED;
        if (memcmp(&self->map.icmp.error_payload, &(typeof(self->map.icmp.error_payload)){0}, sizeof(self->map.icmp.error_payload)) != 0)
            return IS_MAL_FORMED;
    }


    return IS_WELL_FORMED;
}

/* PAYLOAD */

static validity_t   is_well_formed_icmpVx_echo_reply_payload(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    assert(self->ops.has_echo_reply_type(self));

    if (!self->ops.has_echo_reply_type(self))
        return IS_MAL_FORMED;

    const bool  reference_req_has_payload = reference_req->map.icmp.payload_start && reference_req->map.icmp.payload_end && (reference_req->map.icmp.payload_end > reference_req->map.icmp.payload_start);
    const bool  resp_has_payload = has_payload(self);

    // Verify payload presence concordance.
    if (!reference_req_has_payload && !resp_has_payload)
        return IS_WELL_FORMED;
    if (reference_req_has_payload != resp_has_payload)
        return IS_MAL_FORMED;
    
    // Verify pointer presence concordance.
    if ((bool)self->map.icmp.success_payload.timespec != (bool)reference_req->map.icmp.payload_timespec)
        return IS_MAL_FORMED;
    if ((bool)self->map.icmp.success_payload.pattern != (bool)reference_req->map.icmp.payload_pattern)
        return IS_MAL_FORMED;

    // Verify payload's content.
    if (self->map.icmp.success_payload.timespec) {
        struct timespec resp_timespec, max_timespec;
        memcpy(&resp_timespec, self->map.icmp.success_payload.timespec, sizeof(resp_timespec));
        memcpy(&max_timespec, reference_req->map.icmp.payload_timespec, sizeof(max_timespec));
        if (timespec_cmp(resp_timespec, TIMESPEC_ZERO) <= 0 || timespec_cmp(resp_timespec, max_timespec) > 0)
            return IS_MAL_FORMED;
    }

    if (self->map.icmp.success_payload.pattern) {
        const size_t    resp_payload_pattern_size = self->map.icmp.payload_end - self->map.icmp.success_payload.pattern;
        const size_t    reference_req_payload_pattern_size = reference_req->map.icmp.payload_end - reference_req->map.icmp.payload_pattern;

        if (resp_payload_pattern_size != reference_req_payload_pattern_size)
            return IS_MAL_FORMED;

        const size_t    common_payload_pattern_size = resp_payload_pattern_size;
        if (memcmp(self->map.icmp.success_payload.pattern, reference_req->map.icmp.payload_pattern, common_payload_pattern_size) != 0)
            return IS_MAL_FORMED;
    }

    return IS_WELL_FORMED;
}

static validity_t   is_well_formed_icmpVx_error_payload(const struct response_s *self, const req_t *reference_req) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    assert(self->ops.has_solicited_reply_type(self) && !self->ops.has_echo_reply_type(self));

    if (!self->ops.has_solicited_reply_type(self) || self->ops.has_echo_reply_type(self))
        return IS_MAL_FORMED;

    if (!has_payload(self))
        return IS_MAL_FORMED;

    const uint8_t   *embedded_ip_packet = self->map.icmp.error_payload.src_iphdr;
    const uint8_t   *embedded_icmp_msg = self->map.icmp.error_payload.src_icmphdr;
    const uint8_t   *reference_icmp_msg = reference_req->map.icmp.header;

    if (!embedded_ip_packet || !embedded_icmp_msg || !reference_icmp_msg)
        return IS_MAL_FORMED;

    validity_t      validity;

    const size_t    embedded_ip_packet_len = self->map.icmp.payload_end - embedded_ip_packet;
    const size_t    embedded_icmp_msg_len = self->map.icmp.payload_end - embedded_icmp_msg;
    const size_t    reference_icmp_msg_len = reference_req->icmp_msg_length;

    if (embedded_icmp_msg_len > reference_icmp_msg_len || embedded_ip_packet_len <= embedded_icmp_msg_len)
        return IS_MAL_FORMED;

    if ((validity = self->ops.is_well_formed_iphdr(embedded_ip_packet, embedded_ip_packet_len)) != IS_WELL_FORMED)
        return validity;
    // Routers may quote only part of the request: its checksum needs it whole.
    const bool      is_quoted_whole = embedded_icmp_msg_len == reference_icmp_msg_len;
    if (is_quoted_whole && (validity = self->ops.is_well_formed_icmphdr(embedded_icmp_msg, embedded_icmp_msg_len, NULL)) != IS_WELL_FORMED)
        return validity;

    // The error may be about an older request: compare the pattern, not the timestamp.
    const uint8_t   *reference_pattern = reference_req->map.icmp.payload_pattern;
    const uint8_t   *embedded_icmp_payload = self->map.icmp.error_payload.src_payload_start;
    const size_t    embedded_icmp_payload_length = self->map.icmp.payload_end - embedded_icmp_payload;

    if (reference_pattern) {
        const size_t    pattern_offset = reference_pattern - reference_req->map.icmp.payload_start;

        if (embedded_icmp_payload_length > pattern_offset
            && memcmp(embedded_icmp_payload + pattern_offset, reference_pattern, embedded_icmp_payload_length - pattern_offset))
            return IS_MAL_FORMED;
    }

    return IS_WELL_FORMED;
}

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
validity_t  is_well_formed_ipVx_response(const struct response_s *self, const req_t *reference_req) {
    ASSERT_BASE_RESPONSE(self);
    ASSERT_REQUEST(reference_req);

    validity_t  validity;


    if ((validity = is_well_formed_base_response(self)) != IS_WELL_FORMED)
        return validity;

    if (self->map.ip.header)
        if ((validity = self->ops.is_well_formed_iphdr(self->map.ip.header, self->ip_packet_length)) != IS_WELL_FORMED)
            return validity;

    // Errors use the sequence bytes for other data (e.g. the MTU). Once wrapped, every seqnum was sent.
    const uint16_t  last_sent_seqnum = reference_req->ops.parse_icmphdr(reference_req->map.icmp.header, reference_req->icmp_msg_length).seqnum;
    const bool      has_wrapped = reference_req->upsert_count > ICMP_MAX_SEQNUM_VALUE + 1;
    const uint16_t  *max_seqnum = self->ops.has_echo_reply_type(self) && !has_wrapped ? &last_sent_seqnum : NULL;
    if ((validity = self->ops.is_well_formed_icmphdr(self->map.icmp.header, self->icmp_message_length, max_seqnum)) != IS_WELL_FORMED)
        return validity;

    if (self->ops.has_echo_reply_type(self)) {
        return is_well_formed_icmpVx_echo_reply_payload(self, reference_req);
    } else if (self->ops.has_solicited_reply_type(self)) {
        return is_well_formed_icmpVx_error_payload(self, reference_req);
    } else {
        return IS_WELL_FORMED; // We consider unsupported ICMP types as well formed. They should be filtered out by `is_solicited`.
    }
}
