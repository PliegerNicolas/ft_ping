/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   process.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 21:45:54 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/19 12:00:00 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* BOUNDS */

static bool in_response_buffer_bounds(const resp_t *resp, const uint8_t *ptr, const size_t size) {
    assert(resp && resp->buffer);

    if (!resp->buffer)
        return false;
    const uint8_t   *buffer_start = (const uint8_t *)(*resp->buffer);
    const uint8_t   *buffer_end = buffer_start + sizeof(*resp->buffer); // Where sizeof(*rcvd_buffer) == IP_MAX_PACKET_SIZE
    return ptr && (ptr >= buffer_start) && (ptr <= buffer_end) && (size <= (size_t)(buffer_end - ptr));
}

// static bool in_response_icmp_payload_bounds(const resp_t *resp, const uint8_t *ptr, const size_t size) {
//     assert(resp && resp->buffer);

//     if (!resp->buffer)
//         return false;
//     if (!resp->map.icmp.payload_start || !resp->map.icmp.payload_end)
//         return false;
//     const uint8_t   *payload_start = resp->map.icmp.payload_start;
//     const uint8_t   *payload_end = resp->map.icmp.payload_end;
//     return ptr && (ptr >= payload_start) && (ptr <= payload_end) && (size <= (size_t)(payload_end - ptr));
// }

/* SETTERS */

static ssize_t   set_request_ipV4_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_ip_packet_size) {
    assert(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_ip_packet_size))
        return -1;

    if (!is_well_formed_ipV4_hdr(buffer_cursor, assumed_ip_packet_size))
        return 0; // If it's not well formed, we assume the IPv4HDR has been stripped by the kernel. This it is considered successful.

    const ipXhdr_t  ip4hdr = self->ops.parse_iphdr(buffer_cursor, assumed_ip_packet_size);
    const size_t    extended_ip4hdr_size = ip4hdr.header_length + ip4hdr.options_length;

    if (!in_response_buffer_bounds(self, buffer_cursor, extended_ip4hdr_size))
        return -1;

    self->map.ip.header = buffer_cursor + 0;
    self->map.ip.extension_headers = buffer_cursor + ip4hdr.header_length;

    return extended_ip4hdr_size;
}

static ssize_t   set_request_ipV6_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_ip_packet_size) {
    assert(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_ip_packet_size))
        return -1;

    if (!is_well_formed_ipV6_hdr(buffer_cursor, assumed_ip_packet_size))
        return 0; // If it's not well formed, we assume the IPv6HDR has been stripped by the kernel. This it is considered successful.

    const ipXhdr_t  ip6hdr = self->ops.parse_iphdr(buffer_cursor, assumed_ip_packet_size);
    const size_t    extended_ip6hdr_size = ip6hdr.header_length + ip6hdr.options_length;

    if (!in_response_buffer_bounds(self, buffer_cursor, extended_ip6hdr_size))
        return -1;

    self->map.ip.header = buffer_cursor + 0;
    self->map.ip.extension_headers = buffer_cursor + ip6hdr.header_length;

    return extended_ip6hdr_size;
}

static ssize_t   set_request_icmpV4_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_total_icmp_message_size) {
    assert(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;
    if (assumed_total_icmp_message_size < sizeof(struct icmphdr))
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_total_icmp_message_size))
        return -1;

    if (!is_well_formed_icmpV4_hdr(buffer_cursor, assumed_total_icmp_message_size, NULL))
        return -1;

    self->map.icmp.header = buffer_cursor;
    return sizeof(struct icmphdr);
}

static ssize_t   set_request_icmpV6_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_total_icmp_message_size) {
    assert(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;
    if (assumed_total_icmp_message_size < sizeof(struct icmp6_hdr))
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_total_icmp_message_size))
        return -1;

    if (!is_well_formed_icmpV6_hdr(buffer_cursor, assumed_total_icmp_message_size, NULL))
        return -1;

    self->map.icmp.header = buffer_cursor;
    return sizeof(struct icmp6_hdr);
}

static bool set_request_icmpVx_payload(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_total_icmp_message_size) {
    assert(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return false;
    if (!self->map.icmp.header)
        return false;

    uint8_t *payload_start = buffer_cursor;
    if (!in_response_buffer_bounds(self, payload_start, 0))
        return false;

    uint8_t *icmp_message_start = self->map.icmp.header;
    if (!in_response_buffer_bounds(self, icmp_message_start, assumed_total_icmp_message_size))
        return false;

    uint8_t *icmp_message_end = icmp_message_start + assumed_total_icmp_message_size;
    if (!in_response_buffer_bounds(self, icmp_message_end, 0)) // Redundant but let's be safe.
        return false;

    uint8_t *payload_end = icmp_message_end;

    self->map.icmp.payload_start = payload_start;
    self->map.icmp.payload_end = payload_end;
    return true; // Virtual pointer. No actual data is written in the buffer at this point. Refer to the other `set_request_icmpX_payload_*` functions.
}

// static ssize_t   set_request_icmpVx_echo_reply_payload_timespec(struct response_s *self, uint8_t *buffer_cursor) {}
// static ssize_t   set_request_icmpVx_echo_reply_payload_pattern(struct response_s *self, uint8_t *buffer_cursor) {}

// static ssize_t   set_request_icmpVx_error_payload_source_iphdr(struct request_s *self, uint8_t *buffer_cursor, const pingctx_t *pctx) {}
// static ssize_t   set_request_icmpVx_error_payload_source_icmphdr(struct request_s *self, uint8_t *buffer_cursor, const pingctx_t *pctx) {}

/* * ============================== EXTERNAL ============================== * */

/** @note Ensures that each set pointer in `self->map` is within bounds and references a valid memory region for the intended data. */
void    process_ipV4_response(struct response_s *self, icmp_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes) {
    assert(self);
    assert(rcvd_buffer && rcvd_bytes <= IP_MAX_PACKET_SIZE);

    if (!rcvd_buffer || rcvd_bytes > sizeof(*rcvd_buffer)) // Where sizeof(*rcvd_buffer) == IP_MAX_PACKET_SIZE
        return;

    self->ops.clear(self);
    ASSERT_UNINITIALIZED_RESPONSE(self);
    self->buffer = rcvd_buffer;

    uint8_t         *buffer = (*self->buffer);
    const size_t    assumed_ip_packet_size = MIN(rcvd_bytes, sizeof(*rcvd_buffer));

    ssize_t          written_bytes = 0;

    written_bytes = set_request_ipV4_hdr(self, buffer + self->ip_packet_length, assumed_ip_packet_size);
    if (written_bytes < 0)
        return;
    self->ip_packet_length += written_bytes;
    self->icmp_message_length += 0;

    const size_t    assumed_icmp_message_size = (rcvd_bytes > self->ip_packet_length) ? (rcvd_bytes - self->ip_packet_length) : 0;

    written_bytes = set_request_icmpV4_hdr(self, buffer + self->ip_packet_length, assumed_icmp_message_size);
    if (written_bytes < 0)
        return;
    self->ip_packet_length += written_bytes;
    self->icmp_message_length += written_bytes;

    if (!set_request_icmpVx_payload(self, buffer + self->ip_packet_length, assumed_icmp_message_size))
        return;

    // TODO ECHO REPLY PAYLOAD && ICMP ERROR PAYLOAD.
}

/** @note Ensures that each set pointer in `self->map` is within bounds and references a valid memory region for the intended data. */
void    process_ipV6_response(struct response_s *self, icmp_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes) {
    assert(self);
    assert(rcvd_buffer && rcvd_bytes <= IP_MAX_PACKET_SIZE);

    if (!rcvd_buffer || rcvd_bytes > sizeof(*rcvd_buffer)) // Where sizeof(*rcvd_buffer) == IP_MAX_PACKET_SIZE
        return;

    self->ops.clear(self);
    ASSERT_UNINITIALIZED_RESPONSE(self);
    self->buffer = rcvd_buffer;

    uint8_t         *buffer = (*self->buffer);
    const size_t    assumed_ip_packet_size = MIN(rcvd_bytes, sizeof(*rcvd_buffer));

    ssize_t          written_bytes = 0;

    written_bytes = set_request_ipV6_hdr(self, buffer + self->ip_packet_length, assumed_ip_packet_size);
    if (written_bytes < 0)
        return;
    self->ip_packet_length += written_bytes;
    self->icmp_message_length += 0;

    const size_t    assumed_icmp_message_size = (rcvd_bytes > self->ip_packet_length) ? (rcvd_bytes - self->ip_packet_length) : 0;

    written_bytes = set_request_icmpV6_hdr(self, buffer + self->ip_packet_length, assumed_icmp_message_size);
    if (written_bytes < 0)
        return;
    self->ip_packet_length += written_bytes;
    self->icmp_message_length += written_bytes;

    if (!set_request_icmpVx_payload(self, buffer + self->ip_packet_length, assumed_icmp_message_size))
        return;

    // TODO ECHO REPLY PAYLOAD && ICMP ERROR PAYLOAD.
}
