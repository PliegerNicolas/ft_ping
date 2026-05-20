/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   process.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 21:45:54 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/20 12:16:40 by nplieger         ###   ########.fr       */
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

static bool in_response_icmp_payload_bounds(const resp_t *resp, const uint8_t *ptr, const size_t size) {
    assert(resp && resp->buffer);

    if (!resp->buffer)
        return false;
    if (!resp->map.icmp.payload_start || !resp->map.icmp.payload_end)
        return false;
    const uint8_t   *payload_start = resp->map.icmp.payload_start;
    const uint8_t   *payload_end = resp->map.icmp.payload_end;
    return ptr && (ptr >= payload_start) && (ptr <= payload_end) && (size <= (size_t)(payload_end - ptr));
}

/* SETTERS */

static ssize_t   set_request_ipV4_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_ip_packet_size) {
    assert(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_ip_packet_size))
        return -1;

    // We are forced to verify if it's well formed to identify if the IP packet starts with an IPv4HDR or if the kernel has stripped it.
    if (!is_well_formed_ipV4_hdr(buffer_cursor, assumed_ip_packet_size))
        return 0; // We allow the kernel to strip it.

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

    // We are forced to verify if it's well formed to identify if the IP packet starts with an IPv4HDR or if the kernel has stripped it.
    if (!is_well_formed_ipV6_hdr(buffer_cursor, assumed_ip_packet_size))
        return 0;// We allow the kernel to strip it.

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

static ssize_t  set_request_icmpVx_echo_reply_payload(struct response_s *self) {
    assert(self);
    assert(self->map.icmp.payload_start && self->map.icmp.payload_end);

    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end)
        return -1;

    uint8_t *payload_cursor = self->map.icmp.payload_start;
    
    // 1. [OPTIONAL] TIMESPEC
    if (in_response_icmp_payload_bounds(self, payload_cursor, sizeof(struct timespec))) {
        self->map.icmp.success_payload.timespec = payload_cursor;
        payload_cursor += sizeof(struct timespec);
    }

    // 2. [OPTIONAL] HEX_PATTERN
    const size_t    remaining_payload_size = self->map.icmp.payload_end > payload_cursor ? (self->map.icmp.payload_end - payload_cursor) : 0;
    if (in_response_icmp_payload_bounds(self, payload_cursor, remaining_payload_size)) {
        self->map.icmp.success_payload.pattern = payload_cursor;
        payload_cursor += remaining_payload_size;
    }

    const size_t    total_written_bytes = payload_cursor - self->map.icmp.payload_start;
    return total_written_bytes;
}

static ssize_t  set_request_icmpVx_error_payload(struct response_s *self) {
    assert(self);
    assert(self->map.icmp.payload_start && self->map.icmp.payload_end);

    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end)
        return -1;

    // We most probably have a truncated embedded ICMP message.
    // HDR verification and checksum of the embedded IP packet is impossible.

    uint8_t *payload_cursor = self->map.icmp.payload_start;
    size_t  remaining_payload_size;

    // 1. [MANDATORY] SOURCE IPHDR
    remaining_payload_size = self->map.icmp.payload_end > payload_cursor ? (self->map.icmp.payload_end - payload_cursor) : 0;
    if (in_response_icmp_payload_bounds(self, payload_cursor, remaining_payload_size)) {
        const ipXhdr_t  src_ip6hdr = self->ops.parse_iphdr(payload_cursor, remaining_payload_size);
        const size_t    total_ip6hdr_length = src_ip6hdr.header_length + src_ip6hdr.options_length;

        if (!in_response_icmp_payload_bounds(self, payload_cursor, total_ip6hdr_length))
            return -1;

        self->map.icmp.error_payload.src_iphdr = payload_cursor;
        self->map.icmp.error_payload.src_ip_extension_headers = payload_cursor + src_ip6hdr.header_length;
        payload_cursor += total_ip6hdr_length;
    }

    // 2. [MANDATORY] SOURCE ICMPHDR
    remaining_payload_size = self->map.icmp.payload_end > payload_cursor ? (self->map.icmp.payload_end - payload_cursor) : 0;
    if (in_response_icmp_payload_bounds(self, payload_cursor, remaining_payload_size)) {
        const icmpXhdr_t    src_icmphdr = self->ops.parse_icmphdr(payload_cursor, remaining_payload_size);

        if (!in_response_icmp_payload_bounds(self, payload_cursor, src_icmphdr.size))
            return -1;
        self->map.icmp.error_payload.src_icmphdr = payload_cursor;
        payload_cursor += src_icmphdr.size;
    }

    const size_t    total_written_bytes = payload_cursor - self->map.icmp.payload_start;
    return total_written_bytes;
}


/* * ============================== EXTERNAL ============================== * */

/** @note Ensures that each set pointer in `self->map` is within bounds and references a valid memory region for the intended data. */
void    process_ipV4_response(struct response_s *self, ip_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes) {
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

    const size_t    assumed_icmp_payload_size = (self->map.icmp.payload_end > self->map.icmp.payload_start) ? (self->map.icmp.payload_end - self->map.icmp.payload_start) : 0;

    written_bytes = set_request_icmpVx_echo_reply_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_icmp_payload_size)
        return;

    written_bytes = set_request_icmpVx_error_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_icmp_payload_size)
        return;

    self->ip_packet_length += assumed_icmp_payload_size;
    self->icmp_message_length += assumed_icmp_payload_size;

}

/** @note Ensures that each set pointer in `self->map` is within bounds and references a valid memory region for the intended data. */
void    process_ipV6_response(struct response_s *self, ip_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes) {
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

    const size_t    assumed_icmp_payload_size = (self->map.icmp.payload_end > self->map.icmp.payload_start) ? (self->map.icmp.payload_end - self->map.icmp.payload_start) : 0;

    written_bytes = set_request_icmpVx_echo_reply_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_icmp_payload_size)
        return;

    written_bytes = set_request_icmpVx_error_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_icmp_payload_size)
        return;

    self->ip_packet_length += assumed_icmp_payload_size;
    self->icmp_message_length += assumed_icmp_payload_size;
}
