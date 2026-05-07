/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/07 14:51:54 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/* Time */

/**
 * Timeout:
 * - With '--count': Specifies the maximum time to wait for a response to each probe, starting from when the probe is sent, and applies individually to each probe;
 * - Without '--count': Defines a global time limit for the entire ping operation, starting from when the first probe is sent, after which the process will terminate regardless of how many probes have been sent or responses received.
*/

/** @note Refers to the `-t, --timeout` option. */
struct timespec get_global_timeout_expiry_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(!is_counting(pctx) && timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    return timespec_add(pctx->state.timers.start_time, ms_to_timespec((double)pctx->config.params.timeout_s * 1000.0));
};

/** @note Refers to the `-t, --timeout` option. */
struct timespec get_global_timeout_remaining_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(!is_counting(pctx) && timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    return timespec_sub(get_global_timeout_expiry_time(pctx), timespec_now());
};

/** @note Refers to the `-t, --timeout` option. */
bool    has_global_timeout_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    assert(!is_counting(pctx) && timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    return timespec_cmp(timespec_now(), get_global_timeout_expiry_time(pctx)) >= 0;
};



/** @note Refers to the `-t, --timeout` option. */
struct timespec get_per_probe_timeout_expiry_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(is_counting(pctx) && timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    return timespec_add(pctx->state.timers.last_sent_probe_time, ms_to_timespec((double)pctx->config.params.timeout_s * 1000.0));
};

/** @note Refers to the `-t, --timeout` option. */
struct timespec get_per_probe_timeout_remaining_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(is_counting(pctx) && timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    return timespec_sub(get_per_probe_timeout_expiry_time(pctx), timespec_now());
};

/** @note Refers to the `-t, --timeout` option. */
bool    has_per_probe_timeout_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    assert(is_counting(pctx) && timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    return timespec_cmp(timespec_now(), get_per_probe_timeout_expiry_time(pctx)) >= 0;
};

/**
 * Interval:
 * - With '--count': Sets the minimum gap between probes, but is superseded by the Timeout if a response is not received, forcing a synchronous wait before the next probe is sent;
 * - Without '--count': Acts as a fixed cadence for continuous probing until the global Timeout is reached.
*/

/** @note Refers to the `-i, --interval` option. */
struct timespec get_current_interval_expiry_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    return timespec_add(pctx->state.timers.last_sent_probe_time, ms_to_timespec(pctx->config.params.interval_s * 1000.0));
};

/** @note Refers to the `-i, --interval` option. */
struct timespec get_current_interval_remaining_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    return timespec_sub(get_current_interval_expiry_time(pctx), timespec_now());
};

/** @note Refers to the `-i, --interval` option. */
bool    has_current_interval_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    return timespec_cmp(timespec_now(), get_current_interval_expiry_time(pctx)) >= 0;
};

/**
 * Linger:
 * - With '--count': Specifies the time to continue waiting for responses after the last probe is sent, starting from when the last probe is sent, and applies only if at least one probe was sent;
 * - Without '--count': Defines a grace period to wait for responses after the global Timeout is reached.
*/

/** @note Refers to the `-l, --linger` option. */
struct timespec get_linger_expiry_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.linger_start_time, TIMESPEC_ZERO) > 0);
    return timespec_add(pctx->state.timers.linger_start_time, ms_to_timespec((double)pctx->config.params.linger_s * 1000.0));
};

/** @note Refers to the `-l, --linger` option. */
struct timespec get_linger_remaining_time(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.linger_start_time, TIMESPEC_ZERO) > 0);
    return timespec_sub(get_linger_expiry_time(pctx), timespec_now());
};

/** @note Refers to the `-l, --linger` option. */
bool    has_linger_window_elapsed(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.linger_start_time, TIMESPEC_ZERO) > 0);
    return timespec_cmp(timespec_now(), get_linger_expiry_time(pctx)) >= 0;
};

/* Questions */

/** @note Refers to option `-p, --preload` */
bool    is_preloaded(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->state.probes.sent >= pctx->config.params.preload;
}

/** @note Refers to option `-c, --count` */
bool    is_counting(const pingctx_t *pctx) {
    assert(pctx);
    const bool  infinite_probes = pctx->config.params.max_probes == ICMP_INFINITE_MAX_PROBES;
    const bool  no_probes = pctx->config.params.max_probes <= 0;
    return !no_probes && !infinite_probes;
}

/** @param seqnum Must be provided in host byte order */
bool    has_response_been_processed(const pingctx_t *pctx, const uint16_t seqnum) {
    assert(pctx);
    return RCVD_BITMAP_BIT_ISSET(pctx->history.rcvd_bitmap, seqnum);
};

bool    has_sent_at_least_one_probe(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->state.probes.sent > 0;
}

bool    has_sent_all_probes(const pingctx_t *pctx) {
    assert(pctx);
    const bool  sent_all_probes = pctx->state.probes.sent >= pctx->config.params.max_probes;
    return is_counting(pctx) && sent_all_probes;
}

bool    has_received_at_least_one_response(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->state.probes.received > 0;
}

bool    has_received_all_responses(const pingctx_t *pctx) {
    assert(pctx);
    const bool  received_all_probes = pctx->state.probes.received >= pctx->config.params.max_probes;
    return is_counting(pctx) && received_all_probes;
}

/* Stats */

void    calc_rtt(pingctx_t *pctx, const icmpresp_t *icmpresp) {
    assert(pctx);
    assert(icmpresp && timespec_cmp(icmpresp->timers.sent_time, TIMESPEC_ZERO) > 0 && timespec_cmp(icmpresp->timers.rcvd_time, TIMESPEC_ZERO) > 0);

    if (timespec_cmp(icmpresp->timers.rcvd_time, icmpresp->timers.sent_time) < 0)
        return;

    const double rtt = timespec_to_ms(timespec_sub(icmpresp->timers.rcvd_time, icmpresp->timers.sent_time));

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
                .max_probes = options->count == ICMP_INFINITE_MAX_PROBES
                    ? ICMP_INFINITE_MAX_PROBES
                    : CLAMP(options->count, ICMP_MIN_MAX_PROBES, ICMP_MAX_MAX_PROBES),
                .timeout_s = options->timeout_s == ICMP_NO_TIMEOUT
                    ? ICMP_NO_TIMEOUT
                    : CLAMP(options->timeout_s, ICMP_MIN_TIMEOUT_S, ICMP_MAX_TIMEOUT_S),
                .linger_s = CLAMP(options->linger_s, ICMP_MIN_LINGER_S, ICMP_MAX_LINGER_S),
                .interval_s = options->rtf_flood
                    ? ICMP_MIN_INTERVAL_S
                    : CLAMP(options->interval_s, ICMP_MIN_INTERVAL_S, ICMP_MAX_INTERVAL_S),
                .preload = CLAMP(options->preload, ICMP_MIN_PRELOAD, ICMP_MAX_PRELOAD),
                .icmp_payload_size = CLAMP(options->size, ICMP_MIN_PAYLOAD_SIZE, ICMP_MAX_PAYLOAD_SIZE),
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
        .history = {
            .rcvd_bitmap = {0},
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
