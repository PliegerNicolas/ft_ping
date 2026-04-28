/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 01:30:20 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static inline struct timespec   get_ping_timeout_time(const pingctx_t * pctx) {
    assert(pctx && timespec_cmp(pctx->timers.start_time, (struct timespec){0}) > 0);
    const struct timespec   timeout_start = pctx->timers.start_time;
    const struct timespec   timeout_duration = ms_to_timespec((double)pctx->config.timeout_s * 1000.0);
    return timespec_add(timeout_start, timeout_duration);
}

static inline struct timespec   get_next_probe_interval_time(const pingctx_t *pctx) {
    assert(pctx && timespec_cmp(pctx->timers.last_sent_probe_time, (struct timespec){0}) > 0);
    const struct timespec   interval_start = pctx->timers.last_sent_probe_time;
    const struct timespec   interval_duration = ms_to_timespec(pctx->config.interval_s * 1000.0);
    return timespec_add(interval_start, interval_duration);
}

static inline struct timespec   get_probe_linger_expiry_time(const pingctx_t *pctx) {
    assert(pctx && timespec_cmp(pctx->timers.last_sent_probe_time, (struct timespec){0}) > 0);
    const struct timespec   linger_start = pctx->timers.last_sent_probe_time;
    const struct timespec   linger_duration = ms_to_timespec((double)pctx->config.linger_s * 1000.0);
    return timespec_add(linger_start, linger_duration);
}

/* * ============================== EXTERNAL ============================== * */

/* Time */

struct timespec get_remaining_timeout_time(const pingctx_t *pctx) {
    assert(pctx);
    const struct timespec   now = timespec_now();
    const struct timespec   timeout_time = get_ping_timeout_time(pctx);
    if (timespec_cmp(timeout_time, now) <= 0)
        return (struct timespec){0};
    return timespec_sub(timeout_time, now);
}

struct timespec get_remaining_probe_interval_time(const pingctx_t *pctx) {
    assert(pctx);    
    const struct timespec   now = timespec_now();
    const struct timespec   next_interval_time = get_next_probe_interval_time(pctx);
    if (timespec_cmp(next_interval_time, now) <= 0)
        return (struct timespec){0};
    return timespec_sub(next_interval_time, now);
}

struct timespec get_remaining_probe_linger_time(const pingctx_t *pctx) {
    assert(pctx);
    const struct timespec   now = timespec_now();
    const struct timespec   linger_expiry_time = get_probe_linger_expiry_time(pctx);
    if (timespec_cmp(linger_expiry_time, now) <= 0)
        return (struct timespec){0};
    return timespec_sub(linger_expiry_time, now);
}

/* Questions */

/** @note Refers to option `-c, --count` */
bool    has_sent_enough_probes(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.max_probes && (pctx->probes.sent >= pctx->config.max_probes);
}

/** @note Refers to option `-p, --preload` */
bool    is_preloaded(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.preload > 0 && pctx->probes.sent < pctx->config.preload;
}

/** @note Refers to option `-t, --timeout` */
bool    has_timeout_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.timeout_s != 0 && timespec_cmp(timespec_now(), get_ping_timeout_time(pctx)) >= 0;
}

/** @note Refers to option `-i, --interval` */
bool    has_probe_interval_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    return timespec_cmp(timespec_now(), get_next_probe_interval_time(pctx)) >= 0;
}

/** @note Refers to option `-l, --linger` */
bool    has_probe_linger_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.linger_s != 0 && timespec_cmp(timespec_now(), get_probe_linger_expiry_time(pctx)) >= 0;
}

/* Stats */

// const struct timespec   linger_expiry_time(const pingctx_t *pctx) {
//     assert(pctx && timespec_cmp(pctx->timers.last_sent_probe_time, (struct timespec){0}) > 0);
//     return get_probe_remaining_linger_time(pctx);
// }

// const struct timespec   next_probe_interval_time(const pingctx_t *pctx) {
    
// }

// void    wait_until_next_probe_interval(const pingctx_t *pctx) {};
// void    ping_timed_out(const pingctx_t *pctx) {};
// void    


// /** @note Minimum time between each packet */
// void    wait_until_next_probe_interval(const pingctx_t *pctx) {
//     assert(pctx);

//     const struct timespec   interval_wake_time = timespec_add(pctx->timers.last_sent_probe_time, ms_to_timespec(pctx->config.interval_s * 1000.0));

//     if (timespec_cmp(interval_wake_time, timespec_now()) > 0)
//         clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &interval_wake_time, NULL);
// }

// struct timespec get_probe_response_linger_expiry_time(const pingctx_t *pctx) {
//     assert(pctx);
//     assert(timespec_cmp(pctx->timers.last_sent_probe_time, (struct timespec){0}) > 0);

//     if (pctx->config.linger_s == 0 || timespec_cmp(pctx->timers.last_sent_probe_time, (struct timespec){0}) <= 0)
//         return (struct timespec){0};
//     return timespec_add(pctx->timers.last_sent_probe_time, ms_to_timespec((double)pctx->config.linger_s * 1000.0));
// }

// struct timespec get_global_timeout_time(const pingctx_t *pctx) {
//     assert(pctx);
//     assert(timespec_cmp(pctx->timers.global_start_time, (struct timespec){0}) > 0);

//     if (pctx->config.timeout_s == 0 || timespec_cmp(pctx->timers.global_start_time, (struct timespec){0}) <= 0)
//         return (struct timespec){0};
//     return timespec_add(pctx->timers.global_start_time, ms_to_timespec((double)pctx->config.timeout_s * 1000.0));
// }

void    calc_rtt(pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->timers.last_received_probe_time, (struct timespec){0}) > 0);
    assert(timespec_cmp(pctx->timers.last_received_probe_time, pctx->timers.last_sent_probe_time) >= 0);

    if (timespec_cmp(pctx->timers.last_received_probe_time, pctx->timers.last_sent_probe_time) < 0)
        return;

    const double rtt = timespec_to_ms(timespec_sub(pctx->timers.last_received_probe_time, pctx->timers.last_sent_probe_time));

    pctx->stats.rtt_min = MIN(pctx->stats.rtt_min, rtt);
    pctx->stats.rtt_max = MAX(pctx->stats.rtt_max, rtt);
    pctx->stats.rtt_avg = calc_cumulative_rtt_avg(pctx->stats.rtt_avg, rtt, pctx->probes.received);
    pctx->stats.rtt_smean = calc_cumulative_rtt_smean(pctx->stats.rtt_smean, rtt, pctx->probes.received);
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
            .linger_s = MIN(options->linger_s, ICMP_MAX_LINGER_S),
            .interval_s = !options->rtf_flood ? MAX(options->interval_s, ICMP_MIN_INTERVAL_S) : ICMP_MIN_INTERVAL_S,
            .preload = options->preload,
            .payload_size = options->size,
            .hex_pattern = options->hex_pattern,
        },
        .probes = {0},
        .timers = {{0}},
        .stats = {
            .rtt_min = DBL_MAX,
            .rtt_max = DBL_MIN,
            .rtt_avg = 0.0,
            .rtt_smean = 0.0,
        },
        .mode_verbose = options->rtf_verbose,
        .mode_flood = options->rtf_flood,
        .mode_numeric = options->rtf_numeric,
    };

    resolve_ip(sock->ai_family, &pctx.dest.sockaddr, pctx.dest.resolved_ip, sizeof(pctx.dest.resolved_ip));
    if (!pctx.mode_numeric)
        resolve_fqdn(&pctx.dest.sockaddr, pctx.dest.sockaddr_len, pctx.dest.resolved_fqdn, sizeof(pctx.dest.resolved_fqdn));

    return pctx;
}
