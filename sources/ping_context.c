/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/02/12 23:54:38 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note Assumes `pctx->stats.start_time` has been set. */
bool    ping_timed_out(const pingctx_t *pctx) {
    assert(pctx);

    if (pctx->config.timeout_s == 0)
        return false;

    const double    elapsed_ms = timespec_to_ms(timespec_sub(now(), pctx->stats.start_time));
    const double    timeout_ms = (double)pctx->config.timeout_s * 1000.0;
    return elapsed_ms >= timeout_ms;
}

/**
 * @note Return value is ceiled up.
 * @note Assumes `pctx->stats.last_sent_probe_time` has been set.
*/
int ping_linger_time_left_ms(const pingctx_t *pctx) {
    assert(pctx);

    if (pctx->config.linger_s == 0)
        return 0;

    const double elapsed_ms = timespec_to_ms(timespec_sub(now(), pctx->stats.last_sent_probe_time));
    const double linger_ms = (double)pctx->config.linger_s * 1000.0;
    return linger_ms >= elapsed_ms ? (int)CEIL(linger_ms - elapsed_ms) : 0;
}

bool    enough_probes_sent(const pingctx_t *pctx) {
    return !pctx || (pctx->config.max_probes && (pctx->probes.sent >= pctx->config.max_probes));
}

pingctx_t   build_ping_context(
    const options_t *options,
    const sock_t *sock,
    const struct sockaddr *addr,
    const socklen_t addrlen
) {
    assert(sock);
    assert(options);
    assert(addr);

    struct sockaddr_storage std_addr = {0};
    if (addrlen <= sizeof(std_addr))
        memcpy(&std_addr, addr, addrlen);

    pingctx_t   pctx = {
        .socket = sock,
        .dest = {
            .addr = std_addr,
            .addrlen = addrlen,
            .host_operand = options->host_operand,
            .ip = {0},
        },
        .config = {
            .ident = getpid() & 0xFFFF,
            .max_probes = options->count,
            .timeout_s = options->timeout_s,
            .linger_s = options->linger_s,
            .preload = options->preload,
            .payload_size = options->size,
            .hex_pattern = options->hex_pattern,
        },
        .probes = {0},
        .stats = {{0}},
        .mode_verbose = options->rtf_verbose,
        .mode_flood = options->rtf_flood,
        .mode_numeric = options->rtf_numeric,
    };

    switch (sock->ai_family) {
        case AF_INET:
            inet_ntop(sock->ai_family, &((struct sockaddr_in *)&pctx.dest.addr)->sin_addr, pctx.dest.ip, sizeof(pctx.dest.ip));
            break;
        case AF_INET6:
            inet_ntop(sock->ai_family, &((struct sockaddr_in6 *)&pctx.dest.addr)->sin6_addr, pctx.dest.ip, sizeof(pctx.dest.ip));
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }

    return pctx;
}
