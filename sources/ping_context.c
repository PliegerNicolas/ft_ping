/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/30 22:21:28 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static inline struct timespec   get_ping_timeout_time(const pingctx_t * pctx) {
    assert(pctx && timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    const struct timespec   timeout_start = pctx->state.timers.start_time;
    const struct timespec   timeout_duration = ms_to_timespec((double)pctx->config.params.timeout_s * 1000.0);
    return timespec_add(timeout_start, timeout_duration);
}

static inline struct timespec   get_next_probe_interval_time(const pingctx_t *pctx) {
    assert(pctx && timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    const struct timespec   interval_start = pctx->state.timers.last_sent_probe_time;
    const struct timespec   interval_duration = ms_to_timespec(pctx->config.params.interval_s * 1000.0);
    return timespec_add(interval_start, interval_duration);
}

static inline struct timespec   get_probe_linger_expiry_time(const pingctx_t *pctx) {
    assert(pctx && timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    const struct timespec   linger_start = pctx->state.timers.last_sent_probe_time;
    const struct timespec   linger_duration = ms_to_timespec((double)pctx->config.params.linger_s * 1000.0);
    return timespec_add(linger_start, linger_duration);
}

/* * ============================== EXTERNAL ============================== * */

/* Time */

struct timespec get_remaining_timeout_time(const pingctx_t *pctx) {
    assert(pctx);
    const struct timespec   now = timespec_now();
    const struct timespec   timeout_time = get_ping_timeout_time(pctx);
    if (timespec_cmp(timeout_time, now) <= 0)
        return TIMESPEC_ZERO;
    return timespec_sub(timeout_time, now);
}

struct timespec get_remaining_probe_interval_time(const pingctx_t *pctx) {
    assert(pctx);    
    const struct timespec   now = timespec_now();
    const struct timespec   next_interval_time = get_next_probe_interval_time(pctx);
    if (timespec_cmp(next_interval_time, now) <= 0)
        return TIMESPEC_ZERO;
    return timespec_sub(next_interval_time, now);
}

struct timespec get_remaining_probe_linger_time(const pingctx_t *pctx) {
    assert(pctx);
    const struct timespec   now = timespec_now();
    const struct timespec   linger_expiry_time = get_probe_linger_expiry_time(pctx);
    if (timespec_cmp(linger_expiry_time, now) <= 0)
        return TIMESPEC_ZERO;
    return timespec_sub(linger_expiry_time, now);
}

/* Questions */

/** @note Refers to option `-c, --count` */
bool    has_sent_enough_probes(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.params.max_probes && (pctx->state.probes.sent >= pctx->config.params.max_probes);
}

bool    has_received_all_probes(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.params.max_probes && (pctx->state.probes.received >= pctx->config.params.max_probes);
}

/** @note Refers to option `-p, --preload` */
bool    is_preloaded(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.params.preload > 0 && pctx->state.probes.sent < pctx->config.params.preload;
}

/** @note Refers to option `-t, --timeout` */
bool    has_timeout_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.params.timeout_s != 0 && timespec_cmp(timespec_now(), get_ping_timeout_time(pctx)) >= 0;
}

/** @note Refers to option `-i, --interval` */
bool    has_probe_interval_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    return timespec_cmp(timespec_now(), get_next_probe_interval_time(pctx)) >= 0;
}

/** @note Refers to option `-l, --linger` */
bool    has_probe_linger_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.params.linger_s != 0 && timespec_cmp(timespec_now(), get_probe_linger_expiry_time(pctx)) >= 0;
}

/* Stats */

void    calc_rtt(pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.last_received_probe_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_received_probe_time, pctx->state.timers.last_sent_probe_time) >= 0);

    if (timespec_cmp(pctx->state.timers.last_received_probe_time, pctx->state.timers.last_sent_probe_time) < 0)
        return;

    const double rtt = timespec_to_ms(timespec_sub(pctx->state.timers.last_received_probe_time, pctx->state.timers.last_sent_probe_time));

    pctx->state.rtt.min = MIN(pctx->state.rtt.min, rtt);
    pctx->state.rtt.max = MAX(pctx->state.rtt.max, rtt);
    pctx->state.rtt.avg = calc_cumulative_rtt_avg(pctx->state.rtt.avg, rtt, pctx->state.probes.received);
    pctx->state.rtt.smean = calc_cumulative_rtt_smean(pctx->state.rtt.smean, rtt, pctx->state.probes.received);
}

/* Main */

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
        .config = {
            .socket = sock,
            .dest = {
                .sockaddr = std_addr,
                .sockaddr_len = addrlen,
                .input_host = options->host_operand,
            },
            .params = {
                .ident = getpid() & 0xFFFF,
                .max_probes = options->count,
                .timeout_s = options->timeout_s,
                .linger_s = MIN(options->linger_s, ICMP_MAX_LINGER_S),
                .interval_s = options->rtf_flood ? ICMP_MIN_INTERVAL_S : MAX(options->interval_s, ICMP_MIN_INTERVAL_S),
                .preload = options->preload,
                .icmp_payload_size = MIN(options->size, ICMP_MAX_PAYLOAD_SIZE),
                .hex_pattern = options->hex_pattern,
            },
            .mode_verbose = options->rtf_verbose,
            .mode_flood = options->rtf_flood,
            .mode_numeric = options->rtf_numeric,
        },
        .state = {
            .host_info = {
                .fqdn = {0},
                .ip = {0},
            },
            .probes = {0},
            .timers = {{0}},
            .rtt = {
                .last_received = 0,
                .min = DBL_MAX,
                .max = DBL_MIN,
                .avg = 0.0,
                .smean = 0.0,
            },
        },
        .io = {
            .pollset = {
                .fd = sock->fd,
                .events = POLLIN,
                .revents = 0,
            },
            .iov = {0},
            .msg = {0},
            .recvbuf = {0},
            .ctrlbuf = {0},
        },
    };

    resolve_ip(sock->ai_family, &pctx.config.dest.sockaddr, pctx.state.host_info.ip, sizeof(pctx.state.host_info.ip));
    if (!pctx.config.mode_numeric)
        resolve_fqdn(&pctx.config.dest.sockaddr, pctx.config.dest.sockaddr_len, pctx.state.host_info.fqdn, sizeof(pctx.state.host_info.fqdn));

    return pctx;
}
