/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   echo_request_builder.c                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/31 12:38:57 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 23:39:35 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"
#include <stdint.h>

/* * =============================== STATIC =============================== * */

static void fill_buffer_with_hex_pattern(uint8_t *buffer, const size_t buffer_len, const char *hex_pattern) {
    assert(buffer);

    if (buffer_len == 0)
        return;

    uint8_t *buffer_cursor = buffer;
    size_t  leftover_bytes = buffer_len;
    
    if (hex_pattern) {
        const size_t    hex_pattern_len = strlen(hex_pattern);
        while (leftover_bytes > 0) {
            const size_t    expected_hex_chars = MIN(leftover_bytes * 2, hex_pattern_len);
            const size_t    written_bytes = hexstr_to_bytearray(hex_pattern, expected_hex_chars, buffer_cursor, leftover_bytes);
            leftover_bytes -= written_bytes;
            buffer_cursor += written_bytes;
        }
    } else {
        const size_t byte_maximum_value = UINT8_MAX + 1;
        while (leftover_bytes > 0)
            for (size_t i = 0; i < byte_maximum_value && leftover_bytes > 0; i++, leftover_bytes--)
                *buffer_cursor++ = (uint8_t)i;
    }
}

/* * ============================== EXTERNAL ============================== * */

void    init_icmp_echo_request_builder(icmpmsg_t *builder, const pingctx_t *pctx) {
    assert(builder);
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));

    uint8_t *icmp_msg_cursor = builder->message;

    switch(pctx->config.socket->ai_family) {
        case AF_INET:  
            // ICMP header - content
            builder->data.header.v4.type = ICMP_ECHO;
            builder->data.header.v4.code = 0;
            builder->data.header.v4.un.echo.id = htons(pctx->config.params.ident); 
            builder->data.header.v4.un.echo.sequence = htons(0); // Useless htons call but it makes it clearer.
            builder->data.header.v4.checksum = 0;
            // ICMP header - size
            builder->data.header_len = ICMP4_HEADER_SIZE;
            // Payload
            builder->message_len = MIN(sizeof(builder->data.header.v4) + pctx->config.params.icmp_payload_size, ICMP4_MAX_MESSAGE_SIZE);
            memset(icmp_msg_cursor, 0, builder->message_len);
            // Payload - ICMP header
            memcpy(icmp_msg_cursor, &builder->data.header.v4, builder->data.header_len);
            icmp_msg_cursor += builder->data.header_len;
            break;
        case AF_INET6:
            // ICMP header - content
            builder->data.header.v6.icmp6_type = ICMP6_ECHO_REQUEST;
            builder->data.header.v6.icmp6_code = 0;
            builder->data.header.v6.icmp6_id = htons(pctx->config.params.ident);
            builder->data.header.v6.icmp6_seq = htons(0); // Useless htons call but it makes it clearer.
            builder->data.header.v6.icmp6_cksum = 0;
            // ICMP header - size
            builder->data.header_len = ICMP6_HEADER_SIZE;
            // Payload
            builder->message_len = MIN(sizeof(builder->data.header.v6) + pctx->config.params.icmp_payload_size, ICMP6_MAX_MESSAGE_SIZE);
            memset(icmp_msg_cursor, 0, builder->message_len);
            // Payload - ICMP header
            memcpy(icmp_msg_cursor, &builder->data.header.v6, builder->data.header_len);
            icmp_msg_cursor += builder->data.header_len;
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }

    // Payload - timestamp
    if (builder->message_len >= (icmp_msg_cursor - builder->message) + sizeof(pctx->state.timers.last_sent_probe_time)) {
        struct timespec ts = timespec_now();
        memcpy(icmp_msg_cursor, &ts, sizeof(ts));
        icmp_msg_cursor += sizeof(ts);
    }

    // Payload - hex pattern
    const size_t    leftover_bytes = builder->message_len - (icmp_msg_cursor - builder->message);
    fill_buffer_with_hex_pattern(icmp_msg_cursor, leftover_bytes, pctx->config.params.hex_pattern);
};

void    upsert_icmp_echo_request_builder(icmpmsg_t *builder, const pingctx_t *pctx) {
    assert(builder);
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));

    uint8_t *icmp_msg_cursor = builder->message;

    switch(pctx->config.socket->ai_family) {
        case AF_INET:
            // Header
            builder->data.header.v4.un.echo.sequence = htons(ntohs(builder->data.header.v4.un.echo.sequence) + 1);
            builder->data.header.v4.checksum = 0;
            memcpy(icmp_msg_cursor, &builder->data.header.v4, builder->data.header_len);
            icmp_msg_cursor += builder->data.header_len;
            // Payload - timestamp
            if (builder->message_len >= (icmp_msg_cursor - builder->message) + sizeof(struct timespec)) {
                struct timespec ts = timespec_now();
                memcpy(icmp_msg_cursor, &ts, sizeof(ts));
                icmp_msg_cursor += sizeof(ts);
            }
            // Checksum
            builder->data.header.v4.checksum = compute_checksum(builder->message, builder->message_len);
            memcpy(builder->message + offsetof(typeof(builder->data.header.v4), checksum), &builder->data.header.v4.checksum, sizeof(builder->data.header.v4.checksum));
            break;
        case AF_INET6:
            // Header
            builder->data.header.v6.icmp6_seq = htons(ntohs(builder->data.header.v6.icmp6_seq) + 1);
            builder->data.header.v6.icmp6_cksum = 0;
            memcpy(icmp_msg_cursor, &builder->data.header.v6, builder->data.header_len);
            icmp_msg_cursor += builder->data.header_len;
            // Payload - timestamp
            if (builder->message_len >= (icmp_msg_cursor - builder->message) + sizeof(struct timespec)) {
                struct timespec ts = timespec_now();
                memcpy(icmp_msg_cursor, &ts, sizeof(ts));
                icmp_msg_cursor += sizeof(ts);
            }
            // Checksum
            /*
            *   We do not set the the cksum as the kernel and networkstack takes care of it automatically.
            *   It does as we are using `IPPROTO_ICMPV6` protocol as specified here: https://datatracker.ietf.org/doc/html/rfc3542#section-3.1.
            */
            memcpy(builder->message + offsetof(typeof(builder->data.header.v6), icmp6_cksum), &builder->data.header.v6.icmp6_cksum, sizeof(builder->data.header.v6.icmp6_cksum));
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }
};
