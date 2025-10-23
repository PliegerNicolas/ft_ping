/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   packet.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/20 22:17:26 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/23 08:35:37 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

static struct icmphdr   init_icmp4_echo_hdr(const pingctx_t *pctx) {
    assert(pctx);

    return (struct icmphdr) {
        .type = ICMP_ECHO,
        .code = 0,
        .un.echo.id = htons(pctx->p),
        .un.echo.sequence = htons(pctx->probes.sent + 1),
        .checksum = 0,
    };
}

static struct icmp6_hdr   init_icmp6_echo_hdr(const pingctx_t *pctx) {
    assert(pctx);

    return (struct icmp6_hdr) {
        .icmp6_type = ICMP6_ECHO_REQUEST,
        .icmp6_code = 0,
        .icmp6_dataun = {0}, // ???
        .icmp6_cksum = 0,
    };
}

/* * ============================== EXTERNAL ============================== * */

size_t  set_icmp_echo_packet(const pingctx_t *pctx, uint8_t *buffer, const size_t bufflen) {
    assert(pctx);
    assert(buffer);
    assert(bufflen >= ICMP_MIN_PAYLOAD_SIZE && bufflen <= ICMP_MAX_PAYLOAD_SIZE);

    struct timespec ts;
    
    switch (pctx->socket->ai_family) {
        case AF_INET:
            struct icmphdr      icmp4hdr = init_icmp4_echo_hdr(pctx);
            memcpy(buffer, &icmp4hdr, sizeof(icmp4hdr));
            clock_gettime(CLOCK_MONOTONIC, &ts);
            memcpy(buffer + sizeof(icmp4hdr), &ts, sizeof(ts));
            // TODO: fill with '-p' bytes.
            // TODO: checksum.
            break;
        case AF_INET6:
            struct icmp6_hdr    icmp6hdr = init_icmp6_echo_hdr(pctx);
            memcpy(buffer, &icmp6hdr, sizeof(icmp6hdr));
            clock_gettime(CLOCK_MONOTONIC, &ts);
            memcpy(buffer + sizeof(icmp6hdr), &ts, sizeof(ts));
            // TODO: fill with '-p' bytes.
            // TODO: checksum.
            break;
        default:
            break;
    }

    (void)buffer;
    (void)bufflen;

    return 0;
}
