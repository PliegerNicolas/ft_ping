/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   message.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/28 05:34:26 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/28 07:54:02 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

static struct icmphdr   build_icmp4_header(uint16_t ident) {
    return (struct icmphdr) {
        .type = ICMP_ECHO,
        .code = 0,
        .un.echo.id = htons(ident),
        .un.echo.sequence = htons(1),
        .checksum = htons(0),
    };
}

static struct icmp6_hdr   build_icmp6_header(uint16_t ident) {
    struct icmp6_hdr    hdr = {
        .icmp6_type = ICMP6_ECHO_REQUEST,
        .icmp6_code = 0,
        .icmp6_dataun = {{0}},
        .icmp6_cksum = htons(0),
    };
    hdr.icmp6_id = htons(ident);
    hdr.icmp6_seq = htons(1);
    return hdr;
}

/* * ============================== EXTERNAL ============================== * */

/* ************************************************************************** */
/*                                    ECHO                                    */
/* ************************************************************************** */

/* * =============================== STATIC =============================== * */

static int  upsert_icmp_echo_message_header(struct icmp_echo_message_builder_s *self, const int ai_family, const uint16_t ident) {
    assert(self);
    assert(ai_family == AF_INET || ai_family == AF_INET6);
    assert(ident != 0);

    if (ident == 0) {
        errno = EINVAL; // ident should not be 0.
        return -1;
    }

    if (self->header_len == 0) {
        switch(ai_family) {
            case AF_INET:
                self->header.v4 = build_icmp4_header(ident);
                self->header_len = sizeof(self->header.v4);   
                break;
            case AF_INET6:
                self->header.v6 = build_icmp6_header(ident);
                self->header_len = sizeof(self->header.v6);
                break;
            default:
                errno = EAFNOSUPPORT;
                return -1;   
        }
        self->padding_offset += self->header_len;
        self->message_len = self->header_len + self->payload_len;
    } else {
        switch (ai_family) {
            case AF_INET:
                if (self->header_len != sizeof(self->header.v4)) {
                    errno = EINVAL;
                    return -1;
                }
                self->header.v4.un.echo.sequence = htons(ntohs(self->header.v4.un.echo.sequence) + 1);
                break;
            case AF_INET6:
                if (self->header_len != sizeof(self->header.v6)) {
                    errno = EINVAL;
                    return -1;
                }
                self->header.v6.icmp6_seq = htons(ntohs(self->header.v6.icmp6_seq) + 1);
                break;
            default:
                errno = EAFNOSUPPORT;
                return -1;
        }
    }

    if (self->header_len > self->message_len || self->header_len > sizeof(self->message)) {
        errno = EMSGSIZE;
        return -1;
    }

    memcpy(self->message, &self->header, self->header_len);
    return 0;
}

static int  upsert_icmp_echo_message_timestamp(struct icmp_echo_message_builder_s *self) {
    assert(self && self->header_len > 0);

    if (self->header_len == 0) {
        errno = EINVAL; // Header should be initialized first.
        return -1;
    }

    struct timespec ts;
    size_t          timestamp_pos = self->header_len;

    // Not enough space to set a timestamp; skip it.
    if (timestamp_pos + sizeof(ts) > self->message_len)
        return 0;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) < 0)
        return -1; // Sets errno via clock_gettime.

    self->padding_offset = self->header_len + sizeof(ts);
    memcpy(self->message + self->header_len, &ts, sizeof(ts));
    return 0;
}

static void upsert_icmp_echo_message_padding(struct icmp_echo_message_builder_s *self, const char *hex_pattern) {
    assert(self && hex_pattern);
    assert(strchr_non_hex(hex_pattern) == NULL);

    size_t  hex_pattern_len = strlen(hex_pattern);
    size_t  padding_idx = self->padding_offset;
    size_t  hex_pattern_idx = 0;

    while (padding_idx < self->message_len) {
        const uint8_t   high_byte = hex_char_to_byte(hex_pattern[hex_pattern_idx]);
        const uint8_t   low_byte = hex_char_to_byte(hex_pattern[(hex_pattern_idx + 1) % hex_pattern_len]);
        self->message[padding_idx] = (high_byte << 4) | low_byte;
        hex_pattern_idx = (hex_pattern_idx + 2) % hex_pattern_len;
        padding_idx += 1;
    }
}

static int  upsert_icmp_echo_message_cksum(struct icmp_echo_message_builder_s *self, const int ai_family) {
    assert(self);

    switch (ai_family) {
        case AF_INET:
            self->header.v4.checksum = htons(compute_checksum(self->message, self->message_len));
            memcpy(self->message + offsetof(struct icmphdr, checksum), &self->header.v4.checksum, sizeof(self->header.v4.checksum));
            break;
        case AF_INET6:
            self->header.v6.icmp6_cksum = 0; // TODO: check if sufficient.
            // memcpy(self->message + offsetof(struct icmp6_hdr, icmp6_cksum), &self->header.v6.icmp6_cksum, sizeof(self->header.v6.icmp6_cksum));
            break;
        default:
            errno = EAFNOSUPPORT;
            return -1;
    }

    return 0;
}

/* * ============================== EXTERNAL ============================== * */

void    init_icmp_echo_message_builder(icmp_echo_msg_builder_t *bldr, const size_t msg_len) {
    assert(bldr);
    assert(msg_len <= sizeof(((icmp_echo_msg_builder_t*)0)->message));

    // Our ICMP message structure: [ICMP_HDR][PAYLOAD?] <=> [ICMP_HDR][(TIMESTAMP?)(PADDING?)]

    if (bldr) {
        *bldr = (icmp_echo_msg_builder_t) {
            .message = {0},
            .message_len = 0,
            .payload_len = MIN(msg_len, sizeof(((icmp_echo_msg_builder_t*)0)->message)),
            .padding_offset = 0,
            .header = {{0}},
            .header_len = 0,
            .upsert_header = &upsert_icmp_echo_message_header,
            .upsert_timestamp = &upsert_icmp_echo_message_timestamp,
            .upsert_padding = &upsert_icmp_echo_message_padding,
            .upsert_cksum = &upsert_icmp_echo_message_cksum,
        };   
    }
}
