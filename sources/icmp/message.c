/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   message.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/25 04:08:33 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 06:19:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* Headers */

static struct icmphdr   init_icmp4_echo_hdr(const pingctx_t *pctx) {
    assert(pctx);

    return (struct icmphdr) {
        .type = ICMP_ECHO,
        .code = 0,
        .un.echo.id = htons(pctx->config.ident),
        .un.echo.sequence = htons(pctx->probes.sent + 1),
        .checksum = htons(0),
    };
}

static struct icmp6_hdr   init_icmp6_echo_hdr(const pingctx_t *pctx) {
    assert(pctx);

    struct icmp6_hdr    hdr = {
        .icmp6_type = ICMP6_ECHO_REQUEST,
        .icmp6_code = 0,
        .icmp6_dataun = {{0}},
        .icmp6_cksum = htons(0),
    };

    hdr.icmp6_dataun.icmp6_un_data16[0] = htons(pctx->config.ident); // echo.id
    hdr.icmp6_dataun.icmp6_un_data16[1] = htons(pctx->probes.sent + 1); // echo.sequence

    return hdr;
}

/* ICMP message */

static size_t   set_padding_in_icmp_msg(const char *hex_pattern, uint8_t *buffer, const size_t bufflen) {
    assert(buffer);
    assert(hex_pattern && strchr_non_hex(hex_pattern) == NULL);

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

    return written_bytes;
}

/* * ============================== EXTERNAL ============================== * */

int compose_icmp_message(const pingctx_t *pctx, icmp_message_t *icmp_msg, int *last_errno) {
    assert(pctx);
    assert(icmp_msg);
    assert(last_errno);

    assert(pctx->socket->ai_family == AF_INET || pctx->socket->ai_family == AF_INET6);
    assert(pctx->config.packet_size >= ICMP_MIN_MESSAGE_SIZE && pctx->config.packet_size <= ICMP_MAX_MESSAGE_SIZE);

    if (!(pctx->socket->ai_family == AF_INET || pctx->socket->ai_family == AF_INET6))
        return -1;
    if (pctx->config.packet_size < ICMP_MIN_MESSAGE_SIZE || pctx->config.packet_size > ICMP_MAX_MESSAGE_SIZE)
        return -1;

    size_t  target_msglen = pctx->config.packet_size;
    size_t  hdr_position = 0;
    
    icmp_msg->ai_family = pctx->socket->ai_family;
    switch (icmp_msg->ai_family) {
        case AF_INET:
            icmp_msg->hdr.v4 = init_icmp4_echo_hdr(pctx);
            // Copy ICMP header (with cksum set at 0) at the start of the ICMP message.
            if (target_msglen < sizeof(icmp_msg->hdr.v4))
                return -1;
            hdr_position = icmp_msg->msglen;
            memcpy(icmp_msg->msg + icmp_msg->msglen, &icmp_msg->hdr.v4, sizeof(icmp_msg->hdr.v4));
            icmp_msg->msglen += sizeof(icmp_msg->hdr.v4);
            break;
        case AF_INET6:
            icmp_msg->hdr.v6 = init_icmp6_echo_hdr(pctx);
            // Copy ICMP header (with cksum set at 0) at the start of the ICMP message.
            if (target_msglen < sizeof(icmp_msg->hdr.v6))
                return -1;
            hdr_position = icmp_msg->msglen;
            memcpy(icmp_msg->msg + icmp_msg->msglen, &icmp_msg->hdr.v6, sizeof(icmp_msg->hdr.v6));
            icmp_msg->msglen += sizeof(icmp_msg->hdr.v6);
            break;
        default:
            return -1;
    }

    // Set timestamp as first element of payload. It helps us keep the ICMP packet stateless. It's maybe set a bit early.
    {
        struct timespec ts;
        if (target_msglen - icmp_msg->msglen < sizeof(ts))
            return (*icmp_msg = (icmp_message_t){0}), -1;
        if (clock_gettime(CLOCK_MONOTONIC, &ts) < 0) {
            *last_errno = errno;
            return -1;
        }
        memcpy(icmp_msg->msg + icmp_msg->msglen, &ts, sizeof(ts));
        icmp_msg->msglen += sizeof(ts);   
    }

    // Pad the rest of the message with a repeating hex_pattern. It helps with debugging.
    icmp_msg->msglen += set_padding_in_icmp_msg(pctx->config.hex_pattern, icmp_msg->msg + icmp_msg->msglen, target_msglen - icmp_msg->msglen);

    switch (icmp_msg->ai_family) {
        case AF_INET:
            // Calculate the checksum now that the payload is filled as expected.
            icmp_msg->hdr.v4.checksum = htons(compute_checksum(icmp_msg->msg, icmp_msg->msglen));
            // Overwrite the previous header with the one containing the expected checksum value now that it has been calculated.
            memcpy(icmp_msg->msg + hdr_position, &icmp_msg->hdr.v4, sizeof(icmp_msg->hdr.v4));
            break;
        case AF_INET6:
            // TODO: calc checksum for IPv6
            break;
        default:
            return -1;
    }

    for (size_t i = 0; i < icmp_msg->msglen; i++)
        printf("%02X ", icmp_msg->msg[i]);
    printf("\n");

    return 0;
}
