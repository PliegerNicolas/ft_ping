/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   packet.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/20 22:17:26 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 02:10:54 by nplieger         ###   ########.fr       */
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
        .checksum = 0,
    };
}

// static struct icmp6_hdr   init_icmp6_echo_hdr(const pingctx_t *pctx) {
//     assert(pctx);

//     struct icmp6_hdr    hdr = {
//         .icmp6_type = ICMP6_ECHO_REQUEST,
//         .icmp6_code = 0,
//         .icmp6_dataun = {{0}},
//         .icmp6_cksum = 0,
//     };
//     hdr.icmp6_dataun.icmp6_un_data16[0] = htons(pctx->config.ident);
//     hdr.icmp6_dataun.icmp6_un_data16[1] = htons(pctx->probes.sent + 1);

//     return hdr;
// }

/* ... */

static size_t   fill_icmp_payload(const char *hex_pattern, uint8_t *buffer, const size_t bufflen) {
    assert(hex_pattern && strchr_non_hex(hex_pattern) == NULL);
    assert(buffer);

    size_t  hex_pattern_len = strlen(hex_pattern);
    size_t  written_bytes = 0;

    for (size_t i = 0; i < bufflen; ++i) {
        const size_t    hex_pattern_idx = (i * 2) % hex_pattern_len;
        const uint8_t   high = hex_char_to_byte(hex_pattern[hex_pattern_idx]);
        const uint8_t   low = hex_char_to_byte(hex_pattern[(hex_pattern_idx + 1) % hex_pattern_len]);
        buffer[written_bytes++] = (high << 4) | low;
    }

    return written_bytes;
}

/* * ============================== EXTERNAL ============================== * */

size_t  set_icmp_echo_packet(const pingctx_t *pctx, uint8_t *buffer, const size_t bufflen) {
    assert(pctx); // keep ?
    assert(buffer); // keep ?
    assert(bufflen >= ICMP_MIN_PAYLOAD_SIZE && bufflen <= ICMP_MAX_PAYLOAD_SIZE); // keep ?

    size_t  used_bufflen = 0;

    assert(pctx->socket->ai_family == AF_INET);

    // switch (pctx->socket->ai_family) {
    //     case AF_INET:
    //         struct icmphdr      icmp4hdr = init_icmp4_echo_hdr(pctx);
    //         (void)icmp4hdr;
    //         break;
    //     case AF_INET6:
    //         struct icmp6_hdr    icmp6hdr = init_icmp6_echo_hdr(pctx);
    //         (void)icmp6hdr;
    //         break;
    //     default:
    //         break;
    // }

    struct icmphdr      icmp4hdr = init_icmp4_echo_hdr(pctx);
    memcpy(buffer, &icmp4hdr, sizeof(icmp4hdr));
    used_bufflen += sizeof(icmp4hdr);

    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    memcpy(buffer + used_bufflen, &ts, sizeof(ts));
    used_bufflen += sizeof(ts);

    used_bufflen += fill_icmp_payload(pctx->config.payload_fill_pattern, buffer + used_bufflen, bufflen - used_bufflen);    

    icmp4hdr.checksum = compute_checksum(buffer, used_bufflen);
    memcpy(buffer, &icmp4hdr, sizeof(icmp4hdr));

    return 0;
}
