/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   message.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/26 00:38:45 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/26 02:49:11 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* ICMP header */

static struct icmphdr   build_icmp4_hdr(const pingctx_t *pctx) {
    assert(pctx);
    return (struct icmphdr) {
        .type = ICMP_ECHO,
        .code = 0,
        .un.echo.id = htons(pctx->config.ident),
        .un.echo.sequence = htons(pctx->probes.sent + 1),
        .checksum = htons(0),
    };
}

static struct icmp6_hdr build_icmp6_hdr(const pingctx_t *pctx) {
    assert(pctx);
    return (struct icmp6_hdr) {
        .icmp6_type = ICMP6_ECHO_REQUEST,
        .icmp6_code = 0,
        .icmp6_dataun.icmp6_un_data16 = {
            htons(pctx->config.ident), // id
            htons(pctx->probes.sent + 1), // sequence
        },
        .icmp6_cksum = htons(0),
    };
}

/* ICMP padding */

static int  set_timestamp_in_icmp_msg(struct timespec *ts, uint8_t *buffer, const size_t bufflen) {
    assert(ts && buffer);

    if (bufflen >= sizeof(ts) && clock_gettime(CLOCK_MONOTONIC, ts) < 0) {
        (void)errno;
        return -1;
    }
    return 0;
}

static void set_padding_in_icmp_msg(const char *hex_pattern, uint8_t *buffer, const size_t bufflen) {
    assert(buffer && hex_pattern);
    assert(strchr_non_hex(hex_pattern) == NULL);

    size_t  hex_pattern_len = strlen(hex_pattern);
    size_t  written_bytes = 0, hex_pattern_idx = 0;
    uint8_t high_byte = 0, low_byte = 0;

    while (written_bytes < bufflen) {
        high_byte = hex_char_to_byte(hex_pattern[hex_pattern_idx]);
        low_byte = hex_char_to_byte(hex_pattern[(hex_pattern_idx + 1) % hex_pattern_len]);
        buffer[written_bytes] = (high_byte << 4) | low_byte;

        hex_pattern_idx = (hex_pattern_idx + 2) % hex_pattern_len;
        written_bytes += 1;
    }
}


/* * ============================== EXTERNAL ============================== * */

/**
 * @brief Build an ICMP echo message.
 * @note Supports both IPv4 and IPv6
 * @return 0 on success (populates passed `icmp_message_t`) or -1 on failure (errno set).
*/
int compose_icmp_echo_message(const pingctx_t *pctx, icmp_message_t *icmp_msg) {
    assert(pctx && icmp_msg);
    assert(pctx->socket->ai_family == AF_INET || pctx->socket->ai_family == AF_INET6);

    // ICMP message structure: [ICMP_HDR][PAYLOAD?]
    //                     <=> [ICMP_HDR][(TIMESTAMP?)(PADDING?)]

    size_t  hdr_size, payload_size;
    uint8_t *hdr_start, *timestamp_start, *padding_start, *padding_end;

    memset(icmp_msg, 0, sizeof(*icmp_msg));
    icmp_msg->ai_family = pctx->socket->ai_family;

    // Build ICMP header.
    switch (icmp_msg->ai_family) {
        case AF_INET:
            icmp_msg->hdr.v4 = build_icmp4_hdr(pctx);
            hdr_start = icmp_msg->msg;
            timestamp_start = hdr_start + sizeof(icmp_msg->hdr.v4);
            break;
        case AF_INET6:
            icmp_msg->hdr.v6 = build_icmp6_hdr(pctx);
            hdr_start = icmp_msg->msg;
            timestamp_start = hdr_start + sizeof(icmp_msg->hdr.v6);
            break;
        default:
            errno = EAFNOSUPPORT;
            return -1;
    }

    hdr_size = timestamp_start - hdr_start;
    payload_size = pctx->config.payload_size;
    padding_start = timestamp_start + sizeof(icmp_msg->ts);
    padding_end = padding_start + payload_size;
    icmp_msg->msglen = hdr_size + payload_size;

    // Check if ICMP message buffer is big enough.
    if (icmp_msg->msglen > sizeof(icmp_msg->msg)) {
        errno = EMSGSIZE;
        return -1;
    }

    // Populate ICMP msg with computed field.
    memcpy(hdr_start, &icmp_msg->hdr, timestamp_start - hdr_start);
    if (set_timestamp_in_icmp_msg(&icmp_msg->ts, timestamp_start, icmp_msg->msglen - (timestamp_start - hdr_start)) < 0) // Skips if not enough space
        return -1;
    set_padding_in_icmp_msg(pctx->config.hex_pattern, padding_start, icmp_msg->msglen - (padding_end - padding_start)); // Skips if not enough space

    // Compute checksum
    switch (icmp_msg->ai_family) {
        case AF_INET:
            // Calculate the checksum now that the payload is filled as expected.
            icmp_msg->hdr.v4.checksum = htons(compute_checksum(icmp_msg->msg, icmp_msg->msglen));
            // Set the computed checksum also in the ICMP message.
            memcpy(hdr_start + offsetof(struct icmphdr, checksum), &icmp_msg->hdr.v4.checksum, sizeof(icmp_msg->hdr.v4.checksum));
            break;
        case AF_INET6:
            // Ignored assuming the kernel will calculate it for us if kept at 0.
            break;
        default:
            errno = EAFNOSUPPORT;
            return -1;
    }

    // for (size_t i = 0; i < icmp_msg->msglen; i++)
    //     printf("%02X ", icmp_msg->msg[i]);
    // printf("\n");
    
    return 0;
}
