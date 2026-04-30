/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   msg.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/30 22:02:43 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/01 00:05:51 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

static inline uint8_t   *set_ptr_if_in_icmpmsg_bounds(const icmpmsg_t *msg, uint8_t *ptr) {
    assert(msg->length > ICMP_MIN_MESSAGE_SIZE && msg->length <= ICMP_MAX_MESSAGE_SIZE);
    return (ptr >= msg->buffer && ptr < msg->buffer + msg->length) ? ptr : NULL;
}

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

icmpmsg_t   init_icmpmsg(const pingctx_t *pctx) {
    assert(pctx);
    assert(pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6);

    icmpmsg_t       msg = {0};
    icmphdr_t       icmphdr = {0};
    size_t          icmphdr_len = 0;

    // /** @param msg_ptr `icmpmsg_t` @param nptr `size_t` */
    // #define HAS_ENOUGH_SPACE_FOR(msg, nptr) ((size_t)(nptr) <= (icmpmsg_t)(msg)->length)

    // ICMP header.
    switch(pctx->config.socket->ai_family) {
        case AF_INET:
            const struct icmphdr    icmp4hdr = {
                .type = ICMP_ECHO,
                .code = 0,
                .un.echo.id = htons(pctx->config.params.ident),
                .un.echo.sequence = htons(0), // Useless htons call but it makes it clearer.
                .checksum = 0                
            };
            icmphdr.v4 = icmp4hdr;
            icmphdr_len = sizeof(icmp4hdr);
            break;
        case AF_INET6:
            const struct icmp6_hdr  icmp6hdr = {
                .icmp6_type = ICMP6_ECHO_REQUEST,
                .icmp6_code = 0,
                .icmp6_id = htons(pctx->config.params.ident),
                .icmp6_seq = htons(0), // Useless htons call but it makes it clearer.
                .icmp6_cksum = 0
            };
            icmphdr.v6 = icmp6hdr;
            icmphdr_len = sizeof(icmp6hdr);
            break;
        default:
            errno = EAFNOSUPPORT;
            return (icmpmsg_t){0};
    }

    // Sizes
    msg.length = icmphdr_len + pctx->config.params.icmp_payload_size;
    msg.header_len = icmphdr_len;

    // Buffer overlay pointers.
    msg.overlay.header = set_ptr_if_in_icmpmsg_bounds(&msg, msg.buffer);
    assert(msg.overlay.header);
    memcpy(msg.overlay.header, &icmphdr, msg.header_len); // There should always be enough space to copy the header.

    msg.overlay.payload = set_ptr_if_in_icmpmsg_bounds(&msg, msg.buffer + msg.header_len);

    msg.overlay.payload_timestamp = set_ptr_if_in_icmpmsg_bounds(&msg, msg.buffer + msg.header_len);
    if (msg.overlay.payload_timestamp)
        memcpy(msg.overlay.payload_timestamp, &(struct timespec){0}, sizeof(struct timespec));

    msg.overlay.payload_pattern = set_ptr_if_in_icmpmsg_bounds(&msg, msg.buffer + msg.header_len + sizeof(struct timespec));
    if (msg.overlay.payload_pattern)
        fill_buffer_with_hex_pattern(msg.overlay.payload_pattern, msg.length - (msg.overlay.payload_pattern - msg.buffer), pctx->config.params.hex_pattern);

    return msg;
}

void    upsert_icmpmsg(const pingctx_t *pctx, icmpmsg_t *msg) {
    assert(pctx);
    assert(pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6);
    assert(msg);
    assert(msg->length >= ICMP_MIN_MESSAGE_SIZE && msg->length <= ICMP_MAX_MESSAGE_SIZE);
    assert(msg->overlay.header && msg->overlay.payload);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            // header: squence number
            struct icmphdr    *icmp4hdr = (struct icmphdr *)msg->overlay.header;
            icmp4hdr->un.echo.sequence = htons(ntohs(icmp4hdr->un.echo.sequence) + 1);
            // header: reset cksum. Recalculated later.
            icmp4hdr->checksum = 0;
            // payload: timestamp
            if (msg->overlay.payload_timestamp) {
                struct timespec ts = timespec_now();
                memcpy(msg->overlay.payload_timestamp, &ts, sizeof(ts));
            }
            // payload: pattern.
            // - We do not modify as it should never be overwritten.

            icmp4hdr->checksum = compute_checksum(msg->buffer, msg->length);
            break;
        case AF_INET6:
            // header: sequence number
            struct icmp6_hdr    *icmp6hdr = (struct icmp6_hdr *)msg->overlay.header;
            icmp6hdr->icmp6_seq = htons(ntohs(icmp6hdr->icmp6_seq) + 1);
            // header: reset cksum. Recalculated later.
            icmp6hdr->icmp6_cksum = 0;
            // payload: timestamp
            if (msg->overlay.payload_timestamp) {
                struct timespec ts = timespec_now();
                memcpy(msg->overlay.payload_timestamp, &ts, sizeof(ts));
            }
            // payload: pattern.
            // - We do not modify as it should never be overwritten.

            icmp6hdr->icmp6_cksum = compute_checksum(msg->buffer, msg->length);
            break;
        default:
            errno = EAFNOSUPPORT;
            return;
    }
}