/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_host.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/30 00:28:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 17:38:47 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

#define PING_MAIN_LOOP 1
#define PING_PROBE_LOOP 1
#define PING_PROBE_PRELOAD_LOOP 1
#define PING_LINGER_LOOP 1 

/* * =============================== STATIC =============================== * */

/* Poll */

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN | POLLERR));
}

/* Response (IP + ICMP)*/

static bool send_next_icmpmsg(pingctx_t *pctx, icmpmsg_t *icmpmsg) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(icmpmsg);

    const int               target_fd = pctx->config.socket->fd;
    const struct sockaddr   *addr = (struct sockaddr*)&pctx->config.dest.netaddr.sockaddr;
    const socklen_t         addrlen = pctx->config.dest.netaddr.sockaddr_len;

    upsert_icmpmsg(pctx, icmpmsg);
    
    const ssize_t   sent_bytes = sendto(target_fd, icmpmsg->buffer, icmpmsg->length, 0, addr, addrlen);
    if (sent_bytes < 0 || (size_t)sent_bytes != icmpmsg->length)
        return ping_error(0, errno, "sendto failed"), false;

    const struct timespec now = timespec_now();
    pctx->state.timers.last_sent_probe_time = now;
    pctx->state.probes.sent += 1;

    put_ping_sent_probe(pctx, icmpmsg);
    return true;
}

/* Main loop */

static inline bool  stop_pinging(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    return is_interrupted() || has_global_timeout_elapsed(pctx) || has_sent_all_probes(pctx);
}

/* Probe loop */

static inline bool  stop_probing(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    return is_interrupted() || has_global_timeout_elapsed(pctx) || has_current_interval_elapsed(pctx) || has_received_all_responses(pctx);
}

static inline int   set_probe_poll_timeout_ms(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    return CEIL(timespec_to_ms(get_current_interval_remaining_time(pctx)));
}

/* Linger loop */

static inline bool  should_linger(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    const bool  has_pending_responses = has_sent_all_probes(pctx) && !has_received_all_responses(pctx);
    return !is_interrupted() && !has_global_timeout_elapsed(pctx) && has_pending_responses;
}

static inline bool  stop_lingering(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    return is_interrupted() || has_linger_window_elapsed(pctx) | has_received_all_responses(pctx);
}

static inline int   set_linger_poll_timeout_ms(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    return CEIL(timespec_to_ms(get_linger_remaining_time(pctx)));
}

/* * ============================== EXTERNAL ============================== * */

static bool ping_preload(pingctx_t *pctx, icmpmsg_t *icmpmsg) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(icmpmsg);

    if (!is_preloaded(pctx))
        return true;

    while (PING_PROBE_PRELOAD_LOOP) {
        if (is_interrupted() || has_global_timeout_elapsed(pctx) || !is_preloaded(pctx))
            break;
        if (!send_next_icmpmsg(pctx, icmpmsg))
            return false;
    }

    return true;
}

/** @note Per interval: we send one probe. We receive an undetermined number of responses. */
static bool ping_probe(pingctx_t *pctx, icmpmsg_t *icmpmsg) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(icmpmsg);

    if (is_preloaded(pctx))
        if (!ping_preload(pctx, icmpmsg))
            return false;

    if (!send_next_icmpmsg(pctx, icmpmsg))
        return false;

    while (PING_PROBE_LOOP) {
        if (stop_probing(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = set_probe_poll_timeout_ms(pctx);
        if (poll(pctx->io.pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return ping_error(0, errno, "poll failed"), false;
        if (!poll_data_on_socket(pctx->io.pollset->revents))
            continue;

        if (!process_probe_response(pctx, icmpmsg))
            return false;
    }

    return true;
}

static bool ping_linger(pingctx_t * pctx, const icmpmsg_t *ref_icmpmsg) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(ref_icmpmsg);

    while (PING_LINGER_LOOP) {
        if (stop_lingering(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = set_linger_poll_timeout_ms(pctx);
        if (poll(pctx->io.pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return ping_error(0, errno, "poll failed"), false;
        if (!poll_data_on_socket(pctx->io.pollset->revents))
            continue;

        if (!process_probe_response(pctx, ref_icmpmsg))
            return false;
    }

    return true;
}

exit_codes_t    ping_host(pingctx_t *pctx) {
    ASSERT_PCTX(pctx);

    icmpmsg_t   icmpmsg = {0};

    /* Init */
    init_icmpmsg(pctx, &icmpmsg);
    put_ping_initialization(pctx, &icmpmsg);
    pctx->state.timers.start_time = timespec_now();

    signal(SIGINT, sigint_handler);
    while (PING_MAIN_LOOP) {
        if (stop_pinging(pctx))
            break;

        if (!ping_probe(pctx, &icmpmsg))
            return signal(SIGINT, SIG_DFL), EC_ERROR;
    }

    if (should_linger(pctx))
        if (!ping_linger(pctx, &icmpmsg))
            return signal(SIGINT, SIG_DFL), EC_ERROR;

    put_ping_statistics(pctx);
    signal(SIGINT, SIG_DFL);
    return has_received_at_least_one_response(pctx) ? EC_SUCCESS : EC_NO_REPLY;
}
