/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/10 23:14:05 by nplieger         ###   ########.fr       */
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

void    update_stats(pingctx_t *pctx) {
    const double rtt = timespec_to_ms(timespec_sub(pctx->stats.last_received_probe_time, pctx->stats.last_sent_probe_time));

    pctx->stats.rtt_min = MIN(pctx->stats.rtt_min, rtt);
    pctx->stats.rtt_max = MAX(pctx->stats.rtt_max, rtt);
    pctx->stats.rtt_avg = calc_cumulative_rtt_avg(pctx->stats.rtt_avg, rtt, pctx->probes.received);
    pctx->stats.rtt_smean = calc_cumulative_rtt_smean(pctx->stats.rtt_smean, rtt, pctx->probes.received);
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
            .sockaddr = std_addr,
            .sockaddr_len = addrlen,
            .input_host = options->host_operand,
            .resolved_fqdn = {0},
            .resolved_ip = {0},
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
        .stats = {
            .last_received_probe_time = {0, 0},
            .last_sent_probe_time = {0, 0},
            .rtt_min = DBL_MAX,
            .rtt_max = DBL_MIN,
            .rtt_avg = 0.0,
            .rtt_smean = 0.0,
        },
        .mode_verbose = options->rtf_verbose,
        .mode_flood = options->rtf_flood,
        .mode_numeric = options->rtf_numeric,
    };

    // Save ai_canonname
    // Resolve IP
    // Resolve FQDN

    resolve_ip(sock->ai_family, &pctx.dest.sockaddr, pctx.dest.resolved_ip, sizeof(pctx.dest.resolved_ip));
    if (!pctx.mode_numeric)
        resolve_fqdn(&pctx.dest.sockaddr, pctx.dest.sockaddr_len, pctx.dest.resolved_fqdn, sizeof(pctx.dest.resolved_fqdn));

    // switch (sock->ai_family) {
    //     case AF_INET:
    //         inet_ntop(sock->ai_family, &((struct sockaddr_in *)&pctx.dest.sockaddr)->sin_addr, pctx.dest.ip, sizeof(pctx.dest.ip));
    //         break;
    //     case AF_INET6:
    //         inet_ntop(sock->ai_family, &((struct sockaddr_in6 *)&pctx.dest.sockaddr)->sin6_addr, pctx.dest.ip, sizeof(pctx.dest.ip));
    //         break;
    //     default:
    //         errno = EAFNOSUPPORT;
    //         break;
    // }

    return pctx;
}
