/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   process.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 21:45:54 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 23:15:24 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* BOUNDS */

static bool in_response_buffer_bounds(const resp_t *resp, const uint8_t *ptr, const size_t size) {
    ASSERT_BASE_RESPONSE(resp);

    if (!resp->buffer || !*resp->buffer || resp->buffer_length == 0)
        return false;

    const uint8_t   *buffer_start = *resp->buffer;
    const uint8_t   *buffer_end = buffer_start + resp->buffer_length;

    return ptr && (ptr >= buffer_start) && (ptr <= buffer_end) && (size <= (size_t)(buffer_end - ptr)); // Last byte isn't deferencable
}

/* SETTERS */

/* IP HEADERS */

static ssize_t   set_request_ipV4_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_ip_packet_size) {
    ASSERT_BASE_RESPONSE(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_ip_packet_size))
        return -1;

    // We are forced to verify if it's well formed to identify if the IP packet starts with an IPv4HDR or if the kernel has stripped it.
    if (is_well_formed_ipV4_hdr(buffer_cursor, assumed_ip_packet_size) != IS_WELL_FORMED)
        return 0; // We allow the kernel to strip it.

    const ipXhdr_t  ip4hdr = self->ops.parse_iphdr(buffer_cursor, assumed_ip_packet_size);
    const size_t    extended_ip4hdr_size = ip4hdr.base_length + ip4hdr.options_length;

    if (!in_response_buffer_bounds(self, buffer_cursor, extended_ip4hdr_size))
        return -1;

    self->map.ip.header = buffer_cursor + 0;
    self->map.ip.extension_headers = buffer_cursor + ip4hdr.base_length;

    return extended_ip4hdr_size;
}

static ssize_t   set_request_ipV6_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_ip_packet_size) {
    ASSERT_BASE_RESPONSE(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;

    if (!in_response_buffer_bounds(self, buffer_cursor, assumed_ip_packet_size))
        return -1;

    // We are forced to verify if it's well formed to identify if the IP packet starts with an IPv4HDR or if the kernel has stripped it.
    if (is_well_formed_ipV6_hdr(buffer_cursor, assumed_ip_packet_size) != IS_WELL_FORMED)
        return 0; // We allow the kernel to strip it.

    const ipXhdr_t  ip6hdr = self->ops.parse_iphdr(buffer_cursor, assumed_ip_packet_size);
    const size_t    extended_ip6hdr_size = ip6hdr.base_length + ip6hdr.options_length;

    if (!in_response_buffer_bounds(self, buffer_cursor, extended_ip6hdr_size))
        return -1;

    self->map.ip.header = buffer_cursor + 0;
    self->map.ip.extension_headers = buffer_cursor + ip6hdr.base_length;

    return extended_ip6hdr_size;
}

/* ICMP HEADER */

static ssize_t   set_request_icmpV4_hdr(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_total_icmp_message_size) {
    ASSERT_BASE_RESPONSE(self);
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
    ASSERT_BASE_RESPONSE(self);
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

/* ICMP PAYLOAD */

static bool set_request_icmpVx_payload(struct response_s *self, uint8_t *buffer_cursor, const size_t assumed_total_icmp_message_size) {
    ASSERT_BASE_RESPONSE(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return false;
    if (!self->map.icmp.header)
        return false;

    // printf("Assumed total ICMP message size: %zu\n", assumed_total_icmp_message_size);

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

/* ECHO REPLY PAYLOAD */

static ssize_t  set_request_icmpVx_echo_reply_payload(struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);
    assert(self->map.icmp.payload_start && self->map.icmp.payload_end);

    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end || self->map.icmp.payload_end < self->map.icmp.payload_start)
        return -1;

    const size_t    assumed_icmp_payload_size = (size_t)(self->map.icmp.payload_end - self->map.icmp.payload_start);

    uint8_t         *payload_cursor = self->map.icmp.payload_start;
    size_t          written_bytes = 0;

    // 1. [OPTIONAL] TIMESPEC
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        if (remaining_payload_size >= sizeof(struct timespec)) {
            self->map.icmp.success_payload.timespec = payload_cursor;
            payload_cursor += sizeof(struct timespec);
            written_bytes += sizeof(struct timespec);
        }
    }

    // 2. [OPTIONAL] HEX_PATTERN
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        self->map.icmp.success_payload.pattern = remaining_payload_size ? payload_cursor : NULL;
        payload_cursor += remaining_payload_size;
        written_bytes += remaining_payload_size;
    }

    return written_bytes;
}

/* ICMP ERROR PAYLOAD */

static ssize_t  set_request_icmpV4_error_payload(struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);
    assert(self->map.icmp.payload_start && self->map.icmp.payload_end);
    
    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end || self->map.icmp.payload_end < self->map.icmp.payload_start)
        return -1;

    const size_t    assumed_icmp_payload_size = (size_t)(self->map.icmp.payload_end - self->map.icmp.payload_start);
    const size_t    min_required_payload_size = sizeof(struct iphdr) + sizeof(struct icmphdr);

    if (assumed_icmp_payload_size < min_required_payload_size)
        return 0; // If it doesn't match, it's probably a valid ICMP request or an ignored ICMP type.

    uint8_t         *icmp_error_payload_cursor = self->map.icmp.payload_start;
    size_t          written_bytes = 0;

    // 1. [OPTIONAL] SOURCE IPHDR
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        if (remaining_payload_size >= sizeof(struct iphdr)) {
            const ipXhdr_t  src_ip4hdr = self->ops.parse_iphdr(icmp_error_payload_cursor, remaining_payload_size);
            const size_t    total_ip4hdr_length = src_ip4hdr.base_length + src_ip4hdr.options_length;
            if (total_ip4hdr_length <= remaining_payload_size) {
                self->map.icmp.error_payload.src_iphdr = icmp_error_payload_cursor;
                self->map.icmp.error_payload.src_ip_extension_headers = icmp_error_payload_cursor + src_ip4hdr.base_length;

                icmp_error_payload_cursor += total_ip4hdr_length;
                written_bytes += total_ip4hdr_length;
            }
        }
    }

    // 2. [OPTIONAL] SOURCE ICMPHDR
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        if (remaining_payload_size >= sizeof(struct icmphdr)) {
            const icmpXhdr_t    src_icmp4hdr = self->ops.parse_icmphdr(icmp_error_payload_cursor, remaining_payload_size);
            if (src_icmp4hdr.size <= remaining_payload_size) {
                self->map.icmp.error_payload.src_icmphdr = icmp_error_payload_cursor;

                icmp_error_payload_cursor += src_icmp4hdr.size;
                written_bytes += src_icmp4hdr.size;
            }
        }
    }

    // 2. [OPTIONAL] SOURCE ICMP PAYLOAD
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        self->map.icmp.error_payload.src_payload_start = icmp_error_payload_cursor;

        icmp_error_payload_cursor += remaining_payload_size;
        written_bytes += remaining_payload_size;
    }

    return written_bytes;
}

static ssize_t  set_request_icmpV6_error_payload(struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);
    assert(self->map.icmp.payload_start && self->map.icmp.payload_end);
    
    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end || self->map.icmp.payload_end < self->map.icmp.payload_start)
        return -1;

    const size_t    assumed_icmp_payload_size = (size_t)(self->map.icmp.payload_end - self->map.icmp.payload_start);
    const size_t    min_required_payload_size = sizeof(struct ip6_hdr) + sizeof(struct icmp6_hdr);

    if (assumed_icmp_payload_size < min_required_payload_size)
        return 0; // If it doesn't match, it's probably a valid ICMP request or an ignored ICMP type.

    uint8_t         *icmp_error_payload_cursor = self->map.icmp.payload_start;
    size_t          written_bytes = 0;

    // 1. [OPTIONAL] SOURCE IPHDR
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        if (remaining_payload_size >= sizeof(struct ip6_hdr)) {
            const ipXhdr_t  src_ip6hdr = self->ops.parse_iphdr(icmp_error_payload_cursor, remaining_payload_size);
            const size_t    total_ip6hdr_length = src_ip6hdr.base_length + src_ip6hdr.options_length;
            if (total_ip6hdr_length <= remaining_payload_size) {
                self->map.icmp.error_payload.src_iphdr = icmp_error_payload_cursor;
                self->map.icmp.error_payload.src_ip_extension_headers = icmp_error_payload_cursor + src_ip6hdr.base_length;

                icmp_error_payload_cursor += total_ip6hdr_length;
                written_bytes += total_ip6hdr_length;
            }
        }
    }

    // 2. [OPTIONAL] SOURCE ICMPHDR
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        if (remaining_payload_size >= sizeof(struct icmp6_hdr)) {
            const icmpXhdr_t    src_icmp6hdr = self->ops.parse_icmphdr(icmp_error_payload_cursor, remaining_payload_size);
            if (src_icmp6hdr.size <= remaining_payload_size) {
                self->map.icmp.error_payload.src_icmphdr = icmp_error_payload_cursor;

                icmp_error_payload_cursor += src_icmp6hdr.size;
                written_bytes += src_icmp6hdr.size;
            }
        }
    }

    // 2. [OPTIONAL] SOURCE ICMP PAYLOAD
    {
        const size_t    remaining_payload_size = assumed_icmp_payload_size - written_bytes;
        self->map.icmp.error_payload.src_payload_start = icmp_error_payload_cursor;

        icmp_error_payload_cursor += remaining_payload_size;
        written_bytes += remaining_payload_size;
    }

    return written_bytes;
}

/* * ============================== EXTERNAL ============================== * */

/** @note Ensures that each set pointer in `self->map` is within bounds and references a valid memory region for the intended data. */
void    process_ipV4_response(struct response_s *self, uint8_t **rcvd_buffer, const size_t rcvd_bytes) {
    ASSERT_BASE_RESPONSE(self);
    assert(rcvd_buffer && *rcvd_buffer);
    assert(rcvd_bytes <= IP_MAX_PACKET_SIZE);

    if (!rcvd_buffer || !*rcvd_buffer)
        return;
    if (rcvd_bytes == 0 || rcvd_bytes > IP_MAX_PACKET_SIZE)
        return;

    self->ops.clear(self);
    ASSERT_BASE_RESPONSE(self);

    self->buffer = rcvd_buffer;
    self->buffer_length = rcvd_bytes;

    uint8_t         *buffer = (*self->buffer);
    ssize_t         written_bytes = 0;
    const size_t    assumed_ip_packet_size = MIN(rcvd_bytes, IP_MAX_PACKET_SIZE);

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
    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end || self->map.icmp.payload_end < self->map.icmp.payload_start)
        return;

    // From here on: we process in parallel `echo_reply_payload` and `icmp_error_payload` as they reference the same memory region.

    const size_t    assumed_total_icmp_payload_size = self->map.icmp.payload_end - self->map.icmp.payload_start;

    written_bytes = set_request_icmpVx_echo_reply_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_total_icmp_payload_size) {
        bzero(&self->map.icmp.success_payload, sizeof(self->map.icmp.success_payload));
        bzero(&self->map.icmp.error_payload, sizeof(self->map.icmp.error_payload));
        return;
    }

    written_bytes = set_request_icmpV4_error_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_total_icmp_payload_size) {
        bzero(&self->map.icmp.success_payload, sizeof(self->map.icmp.success_payload));
        bzero(&self->map.icmp.error_payload, sizeof(self->map.icmp.error_payload));
        return;
    }

    self->ip_packet_length += assumed_total_icmp_payload_size;
    self->icmp_message_length += assumed_total_icmp_payload_size;
}

/** @note Ensures that each set pointer in `self->map` is within bounds and references a valid memory region for the intended data. */
void    process_ipV6_response(struct response_s *self, uint8_t **rcvd_buffer, const size_t rcvd_bytes) {
    ASSERT_BASE_RESPONSE(self);
    assert(rcvd_buffer && *rcvd_buffer);
    assert(rcvd_bytes <= IP_MAX_PACKET_SIZE);

    if (!rcvd_buffer || !*rcvd_buffer)
        return;
    if (rcvd_bytes == 0 || rcvd_bytes > IP_MAX_PACKET_SIZE)
        return;

    self->ops.clear(self);
    ASSERT_BASE_RESPONSE(self);

    self->buffer = rcvd_buffer;
    self->buffer_length = rcvd_bytes;

    uint8_t         *buffer = (*self->buffer);
    ssize_t         written_bytes = 0;
    const size_t    assumed_ip_packet_size = MIN(rcvd_bytes, IP_MAX_PACKET_SIZE);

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
    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end || self->map.icmp.payload_end < self->map.icmp.payload_start)
        return;

    const size_t    assumed_total_icmp_payload_size = self->map.icmp.payload_end - self->map.icmp.payload_start;

    // From here on we process in parallel `echo_reply_payload` and `icmp_error_payload` as they reference the same memory region.
    // This implies that any of the functions bellow assume that any set pointers should be considered optional.

    written_bytes = set_request_icmpVx_echo_reply_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_total_icmp_payload_size) {
        bzero(&self->map.icmp.success_payload, sizeof(self->map.icmp.success_payload));
        bzero(&self->map.icmp.error_payload, sizeof(self->map.icmp.error_payload));
        return;
    }

    written_bytes = set_request_icmpV6_error_payload(self);
    if (written_bytes < 0 || (size_t)written_bytes > assumed_total_icmp_payload_size) {
        bzero(&self->map.icmp.success_payload, sizeof(self->map.icmp.success_payload));
        bzero(&self->map.icmp.error_payload, sizeof(self->map.icmp.error_payload));
        return;
    }

    self->ip_packet_length += assumed_total_icmp_payload_size;
    self->icmp_message_length += assumed_total_icmp_payload_size;
}
