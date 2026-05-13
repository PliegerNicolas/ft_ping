/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   req.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/30 22:02:43 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/11 13:50:24 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"
#include "ping.h"

/* * =============================== STATIC =============================== * */

/* Utils */

static inline bool  in_icmpmsg_bounds(const icmpmsg_t *msg, const uint8_t *ptr) {
    assert(msg->length > ICMP_MIN_MESSAGE_SIZE && msg->length <= ICMP_MAX_MESSAGE_SIZE);
    return ptr >= msg->buffer && ptr < msg->buffer + msg->length;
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

/* UTILS */

uint16_t    extract_icmp_seqnum_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    assert(icmpmsg && icmpmsg->overlay.header && icmpmsg->overlay.header_len == infer_icmphdr_size(pctx->config.socket->ai_family));

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpmsg->overlay.header;
            return ntohs(icmp4hdr->un.echo.sequence);
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpmsg->overlay.header;
            return ntohs(icmp6hdr->icmp6_seq);
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

uint16_t    extract_icmp_ident_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    assert(icmpmsg && icmpmsg->overlay.header && icmpmsg->overlay.header_len == infer_icmphdr_size(pctx->config.socket->ai_family));

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpmsg->overlay.header;
            return ntohs(icmp4hdr->un.echo.id);
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpmsg->overlay.header;
            return ntohs(icmp6hdr->icmp6_id);
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

uint8_t extract_icmp_code_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    assert(icmpmsg && icmpmsg->overlay.header && icmpmsg->overlay.header_len == infer_icmphdr_size(pctx->config.socket->ai_family));

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpmsg->overlay.header;
            return icmp4hdr->code;
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpmsg->overlay.header;
            return icmp6hdr->icmp6_code;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

uint8_t extract_icmp_type_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    assert(icmpmsg && icmpmsg->overlay.header && icmpmsg->overlay.header_len == infer_icmphdr_size(pctx->config.socket->ai_family));

     switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpmsg->overlay.header;
            return icmp4hdr->type;
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpmsg->overlay.header;
            return icmp6hdr->icmp6_type;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

/* MAIN */

void    init_icmpmsg(const pingctx_t *pctx, icmpmsg_t *icmpmsg) {
    assert(pctx);
    assert(pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6);
    assert(icmpmsg && memcmp(icmpmsg, &(icmpmsg_t){0}, sizeof(icmpmsg_t)) == 0);
    assert(sizeof(icmpmsg->buffer) >= ICMP_MIN_MESSAGE_SIZE && sizeof(icmpmsg->buffer) <= ICMP_MAX_MESSAGE_SIZE);

    const int       ai_family = pctx->config.socket->ai_family;
    const size_t    icmp_payload_size = pctx->config.params.icmp_payload_size; 

    icmphdr_t   icmphdr = {0};
    switch(ai_family) {
        case AF_INET:
            icmphdr.header.v4 = (struct icmphdr){
                .type = ICMP_ECHO,
                .code = 0,
                .un.echo.id = htons(pctx->config.params.ident),
                .un.echo.sequence = htons(-1), // We increment before each send. The first seqnum would be 0.
                .checksum = 0,
            };
            icmphdr.header_len = sizeof(icmphdr.header.v4);
            break;
        case AF_INET6:
            icmphdr.header.v6 = (struct icmp6_hdr){
                .icmp6_type = ICMP6_ECHO_REQUEST,
                .icmp6_code = 0,
                .icmp6_id = htons(pctx->config.params.ident),
                .icmp6_seq = htons(-1), // We increment before each send. The first seqnum would be 0.
                .icmp6_cksum = 0,
            };
            icmphdr.header_len = sizeof(icmphdr.header.v6);
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }
    
    // Buffer: [ICMPHDR][PAYLOAD [TIMESPEC][PATTERN]]
    icmpmsg->length = icmphdr.header_len + icmp_payload_size;
    uint8_t   *rel_start_ptr = icmpmsg->buffer;
    uint8_t   *rel_end_ptr = NULL;

    // Set HEADER
    rel_end_ptr = rel_start_ptr + icmphdr.header_len;
    if (in_icmpmsg_bounds(icmpmsg, rel_start_ptr) && in_icmpmsg_bounds(icmpmsg, rel_end_ptr - 1)) {
        icmpmsg->overlay.header = rel_start_ptr;
        icmpmsg->overlay.header_len = icmphdr.header_len;
        memcpy(icmpmsg->overlay.header, &icmphdr, icmpmsg->overlay.header_len);
        rel_start_ptr = rel_end_ptr;
    }

    // Set PAYLOAD
    rel_end_ptr = rel_start_ptr + 0;
    if (in_icmpmsg_bounds(icmpmsg, rel_start_ptr) && in_icmpmsg_bounds(icmpmsg, rel_end_ptr - 1)) {
        icmpmsg->overlay.payload = rel_start_ptr;
        // Could `bzero()` it, but it's unecessary as it will be fully overwritten.
        rel_start_ptr = rel_end_ptr;
    }

    // Set PAYLOAD: TIMESTAMP
    rel_end_ptr = rel_start_ptr + sizeof(struct timespec);
    if (in_icmpmsg_bounds(icmpmsg, rel_start_ptr) && in_icmpmsg_bounds(icmpmsg, rel_end_ptr - 1)) {
        icmpmsg->overlay.payload_timestamp = rel_start_ptr;
        const struct timespec   timespec_zero = TIMESPEC_ZERO;
        memcpy(rel_start_ptr, &timespec_zero, sizeof(timespec_zero));
        rel_start_ptr = rel_end_ptr;
    }

    // Set PAYLOAD: PATTERN
    rel_end_ptr = icmpmsg->buffer + icmpmsg->length;
    if (in_icmpmsg_bounds(icmpmsg, rel_start_ptr) && in_icmpmsg_bounds(icmpmsg, rel_end_ptr - 1)) {
        icmpmsg->overlay.payload_pattern = rel_start_ptr;
        const size_t pattern_length = rel_end_ptr - rel_start_ptr;
        fill_buffer_with_hex_pattern(icmpmsg->overlay.payload_pattern, pattern_length, pctx->config.params.hex_pattern);
        rel_start_ptr = rel_end_ptr;
    }
}

void    upsert_icmpmsg(const pingctx_t *pctx, icmpmsg_t *msg) {
    assert(pctx);
    assert(pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6);
    assert(msg);
    assert(msg->length >= ICMP_MIN_MESSAGE_SIZE && msg->length <= ICMP_MAX_MESSAGE_SIZE);
    assert(msg->overlay.header && msg->overlay.payload);

    const int   ai_family = pctx->config.socket->ai_family;
    uint8_t     *payload_timestamp_ptr;

    switch (ai_family) {
        case AF_INET:
            // 1. Increment `seqnum`
            struct icmphdr    *icmp4hdr = (struct icmphdr *)msg->overlay.header;
            icmp4hdr->un.echo.sequence = htons(ntohs(icmp4hdr->un.echo.sequence) + 1);

            // 2. Update payload timestamp.
            payload_timestamp_ptr = msg->overlay.payload_timestamp;
            if (payload_timestamp_ptr && in_icmpmsg_bounds(msg, payload_timestamp_ptr + sizeof(struct timespec) - 1))
                *(struct timespec *)payload_timestamp_ptr = timespec_now();

            // 3. Recalculate checksum.
            icmp4hdr->checksum = 0;
            icmp4hdr->checksum = compute_checksum(msg->buffer, msg->length);
            break;
        case AF_INET6:
            // 1. Increment `seqnum`
            struct icmp6_hdr    *icmp6hdr = (struct icmp6_hdr *)msg->overlay.header;
            icmp6hdr->icmp6_seq = htons(ntohs(icmp6hdr->icmp6_seq) + 1);

            // 2. Update payload timestamp.
            payload_timestamp_ptr = msg->overlay.payload_timestamp;
            if (payload_timestamp_ptr && in_icmpmsg_bounds(msg, payload_timestamp_ptr + sizeof(struct timespec) - 1))
                *(struct timespec *)payload_timestamp_ptr = timespec_now();

            // 3. Recalculate checksum.
            icmp6hdr->icmp6_cksum = 0;
            // We assume the calculation is handled by the kernel.
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }
}
