/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   response.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:33:31 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/16 00:33:06 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =========================== STATIC: UTILS ============================ * */

static inline bool  is_in_response_buffer_bounds(const resp_t *resp, const uint8_t *cursor, size_t size) {
    ASSERT_RESPONSE(resp);
    const uint8_t   *buffer_start = *resp->buffer;
    const uint8_t   *buffer_end = *resp->buffer + sizeof(resp->buffer);
    return cursor && cursor >= buffer_start && cursor < buffer_end && (cursor + size) <= buffer_end;
}

static size_t   guess_ip4hdr_size(const uint8_t (*rcvd_buffer)[ICMP_MAX_PACKET_SIZE], const size_t rcvd_bytes) {
    assert(rcvd_buffer);
    assert(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE);

    if (rcvd_bytes < sizeof(struct iphdr))
        return 0;

    struct iphdr    ip4hdr = {0};
    memcpy(&ip4hdr, rcvd_buffer, sizeof(ip4hdr));

    const size_t    ip4hdr_base_size = sizeof(ip4hdr);
    const size_t    ip4hdr_extended_size = ip4hdr.ihl * 4;

    if (ip4hdr.version != 4)
        return 0;
    if (ip4hdr_extended_size < ip4hdr_base_size || ip4hdr_extended_size > rcvd_bytes)
        return 0;
    if (compute_checksum(*rcvd_buffer, ip4hdr_extended_size) != 0)
        return 0;

    return ip4hdr_extended_size;
};

static size_t   guess_ip6hdr_size(const uint8_t (*rcvd_buffer)[ICMP_MAX_PACKET_SIZE], const size_t rcvd_bytes) {
    assert(rcvd_buffer);
    assert(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE);

    if (rcvd_bytes < sizeof(struct ip6_hdr))
        return 0;

    struct ip6_hdr  ip6hdr = {0};
    memcpy(&ip6hdr, rcvd_buffer, sizeof(ip6hdr));

    const size_t    ip6hdr_base_size = sizeof(ip6hdr);
    size_t          ip6hdr_extended_size;

    if ((ip6hdr.ip6_vfc >> 4) != 6)
        return 0;

    ip6hdr_extended_size = ip6hdr_base_size + 0;

    if (ip6hdr_extended_size < ip6hdr_base_size || ip6hdr_extended_size > rcvd_bytes)
        return 0;

    /**
     * See [RFC 3542: Section 3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1)
     * TL;DR: We let the kernel and network stack handle the checksum check for incoming IPv6 packets for us.
     * It does so because we use IPPROTO_ICMPV6 as the protocol when creating the socket.
    */

    return ip6hdr_extended_size;
};

/* * ============================ STATIC: OPS ============================= * */

/* CLEAR */

void    clear_response(struct response_s *self) {
    ASSERT_RESPONSE(self);

    typeof(self->ops)   saved_ops = self->ops;
    *self = (struct response_s){0};
    self->ops = saved_ops;
}

/* PROCESS */

bool    process_ipv4_response(struct response_s *self, uint8_t (*rcvd_buffer)[ICMP_MAX_PACKET_SIZE], const size_t rcvd_bytes) {
    // TODO: READ DATA DIRECTLY HERE
    ASSERT_RESPONSE(self);
    assert(rcvd_buffer && *rcvd_buffer);

    // We proceed blindly. This functions does not validate anything. See `is_valid_ipv4_response`.

    self->ops.clear(self);

    if (!rcvd_buffer || rcvd_bytes < ICMP_MIN_PACKET_SIZE || rcvd_bytes > ICMP_MAX_PACKET_SIZE)
        return;

    self->buffer = rcvd_buffer;
    self->icmp_packet_length = rcvd_bytes;
    self->icmp_message_length = rcvd_bytes;

    uint8_t *buffer_cursor = *self->buffer;

    {
        const size_t    ip4hdr_size = guess_ip4hdr_size(rcvd_buffer, rcvd_bytes);
        const size_t    min_ip4hdr_size = sizeof(struct iphdr);

        if (ip4hdr_size >= min_ip4hdr_size && is_in_response_buffer_bounds(self, buffer_cursor, ip4hdr_size)) {
            self->map.ip.header = buffer_cursor;
            const size_t    ip4hdr_extended_size = ip4hdr_size - min_ip4hdr_size;
            if (ip4hdr_extended_size > 0)
                self->map.ip.extension_headers = buffer_cursor + min_ip4hdr_size;
            buffer_cursor += ip4hdr_size;
            self->icmp_message_length -= ip4hdr_size;
        }
    }

    {
        if (!is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct icmphdr))) {
            assert(0 && "Not enough space for ICMP header in response buffer.");
            errno = EOVERFLOW;
            return;
        }
        self->map.icmp.header = buffer_cursor;
        buffer_cursor += sizeof(struct icmphdr);
    }

    size_t  remaining_payload_size = ((*rcvd_buffer) + rcvd_bytes) - buffer_cursor;

    {
        if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
            return;
        self->map.icmp.payload = buffer_cursor;
    }

    {
        if (is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct timespec))) {
            self->map.icmp.payload_timespec = buffer_cursor;
            buffer_cursor += sizeof(struct timespec);
            remaining_payload_size -= sizeof(struct timespec);
        }
    }

    {
        if (remaining_payload_size > 0) {
            self->map.icmp.payload_pattern = buffer_cursor;
            buffer_cursor += remaining_payload_size;
            remaining_payload_size = 0;
        }
    }
}

bool    process_ipv6_response(struct response_s *self, uint8_t (*rcvd_buffer)[ICMP_MAX_PACKET_SIZE], const size_t rcvd_bytes) {
    // TODO: READ DATA DIRECTLY HERE
    ASSERT_RESPONSE(self);
    assert(rcvd_buffer && *rcvd_buffer);

    self->ops.clear(self);
    
    // We proceed blindly. This functions does not validate anything. See `is_valid_ipv6_response`.

    if (!rcvd_buffer || !(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE))
        return;

    self->buffer = rcvd_buffer;
    self->icmp_packet_length = rcvd_bytes;
    self->icmp_message_length = rcvd_bytes;

    uint8_t *buffer_cursor = *self->buffer;

    {
        const size_t    ip6hdr_size = guess_ip6hdr_size(rcvd_buffer, rcvd_bytes);
        const size_t    min_ip6hdr_size = sizeof(struct ip6_hdr);

        if (ip6hdr_size >= min_ip6hdr_size && is_in_response_buffer_bounds(self, buffer_cursor, ip6hdr_size)) {
            self->map.ip.header = buffer_cursor;
            const size_t    ip6hdr_extended_size = ip6hdr_size - min_ip6hdr_size;
            if (ip6hdr_extended_size > 0)
                self->map.ip.extension_headers = buffer_cursor + min_ip6hdr_size;
            buffer_cursor += ip6hdr_size;
            self->icmp_message_length -= ip6hdr_size;
        }
    }

    {
        if (!is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct icmp6_hdr))) {
            assert(0 && "Not enough space for ICMP header in response buffer.");
            errno = EOVERFLOW;
            return;
        }
        self->map.icmp.header = buffer_cursor;
        buffer_cursor += sizeof(struct icmp6_hdr);
    }

    size_t  remaining_payload_size = ((*rcvd_buffer) + rcvd_bytes) - buffer_cursor;

    {
        if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
            return;
        self->map.icmp.payload = buffer_cursor;
    }

    {
        if (is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct timespec))) {
            self->map.icmp.payload_timespec = buffer_cursor;
            buffer_cursor += sizeof(struct timespec);
            remaining_payload_size -= sizeof(struct timespec);
        }
    }

    {
        if (remaining_payload_size > 0) {
            self->map.icmp.payload_pattern = buffer_cursor;
            buffer_cursor += remaining_payload_size;
            remaining_payload_size = 0;
        }
    }
}

/* VALIDATE */

bool    is_valid_ipv4_response(const struct response_s *self) {
    ASSERT_PROCESSED_RESPONSE(self);
    return true;
}

bool    is_valid_ipv6_response(const struct response_s *self) {
    ASSERT_PROCESSED_RESPONSE(self);
    return true;
}

/* IS_AUTHENTIC */

bool    is_authentic_ipv4_response(const struct response_s *self) {
    ASSERT_PROCESSED_RESPONSE(self);
    return true;
}

bool    is_authentic_ipv6_response(const struct response_s *self) {
    ASSERT_PROCESSED_RESPONSE(self);
    return true;
}

/* IS_DUPLICATE */

bool    is_duplicate_ipv4_response(const struct response_s *self) {
    ASSERT_PROCESSED_RESPONSE(self);
    return false;
}

bool    is_duplicate_ipv6_response(const struct response_s *self) {
    ASSERT_PROCESSED_RESPONSE(self);
    return false;
}

/* * ============================== EXTERNAL ============================== * */

void    set_response_ops(resp_t *resp, const sock_t *socket) {
    assert(resp);
    assert(memcmp(resp, &(typeof(*resp)){0}, sizeof(*resp)) == 0);
    assert(socket);
    assert(socket->fd >= 0 && (socket->ai_family == AF_INET || socket->ai_family == AF_INET6));

    switch(socket->ai_family) {
        case AF_INET:
            resp->ops.process = process_ipv4_response;
            resp->ops.is_valid = is_valid_ipv4_response;
            resp->ops.is_authentic = is_authentic_ipv4_response;
            resp->ops.is_duplicate = is_duplicate_ipv4_response;
            break;
        case AF_INET6:
            resp->ops.process = process_ipv6_response;
            resp->ops.is_valid = is_valid_ipv6_response;
            resp->ops.is_authentic = is_authentic_ipv6_response;
            resp->ops.is_duplicate = is_duplicate_ipv6_response;
            break;
        default:
            errno = EAFNOSUPPORT;
            return;
    }

    resp->ops.clear = clear_response;
};