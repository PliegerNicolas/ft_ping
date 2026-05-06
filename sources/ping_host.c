/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_host.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/30 00:28:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/06 13:49:33 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

#define PING_MAIN_LOOP 1
#define PING_PROBE_LOOP 1
#define PING_LINGER_LOOP 1 

/* * =============================== STATIC =============================== * */

/* Poll */

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN | POLLERR));
}

/* Interval */

static inline void  wait_until_next_probe_interval(const pingctx_t *pctx) {
    assert(pctx);
    const struct timespec   remaining_probe_interval_time = get_remaining_probe_interval_time(pctx);
    if (timespec_cmp(remaining_probe_interval_time, TIMESPEC_ZERO) > 0)
        nanosleep(&remaining_probe_interval_time, NULL);
}

/* Response (IP + ICMP)*/

static bool send_next_icmpmsg(pingctx_t *pctx, icmpmsg_t *icmpmsg) {
    assert(pctx);
    assert(pctx->config.socket->fd >= 0 && pctx->config.dest.sockaddr_len > 0);
    assert(pctx->io.pollset.fd >= 0 && pctx->io.pollset.events == POLLIN);
    assert(pctx->io.msg.msg_iov && pctx->io.msg.msg_iovlen == 1);
    assert(icmpmsg && (icmpmsg->length > ICMP_MIN_MESSAGE_SIZE && icmpmsg->length < ICMP_MAX_MESSAGE_SIZE));

    const int               target_fd = pctx->config.socket->fd;
    const struct sockaddr   *addr = (struct sockaddr*)&pctx->config.dest.sockaddr;
    const socklen_t         addrlen = pctx->config.dest.sockaddr_len;

    upsert_icmpmsg(pctx, icmpmsg);
    // debug_scan_icmpmsg_buffer(pctx->config.socket->ai_family, icmpmsg->buffer, icmpmsg->length);
    
    const ssize_t   sent_bytes = sendto(target_fd, icmpmsg->buffer, icmpmsg->length, 0, addr, addrlen);
    if (sent_bytes < 0 || (size_t)sent_bytes != icmpmsg->length)
        return false;

    const struct timespec now = timespec_now();
    pctx->state.timers.last_sent_probe_time = now;
    pctx->state.probes.sent += 1;

    return true;
}

/* Probe loop */

static inline bool  should_wait_for_interval(const pingctx_t *pctx) {
    assert(pctx);
    return !is_interrupted() && (!has_timeout_elapsed(pctx));
}

/* Linger loop */

static inline bool  should_linger(const pingctx_t *pctx) {
    assert(pctx);
    return !is_interrupted() && (has_sent_enough_probes(pctx) && !has_received_all_responses(pctx));
}

static inline bool  exit_linger_loop(const pingctx_t *pctx) {
    assert(pctx);
    return is_interrupted() || (has_received_all_responses(pctx) || has_probe_linger_elapsed(pctx));
}

/* * ============================== EXTERNAL ============================== * */

/** @note Per interval: we send one probe. We receive an undetermined number of responses. */
static bool ping_probe(pingctx_t *pctx, icmpmsg_t *icmpmsg) {
    assert(pctx);
    assert(pctx->config.socket->fd >= 0 && pctx->config.dest.sockaddr_len > 0);
    assert(pctx->io.pollset.fd >= 0 && pctx->io.pollset.events == POLLIN);
    assert(pctx->io.msg.msg_iov && pctx->io.msg.msg_iovlen == 1);
    assert(icmpmsg && (icmpmsg->length >= ICMP_MIN_MESSAGE_SIZE && icmpmsg->length < ICMP_MAX_MESSAGE_SIZE));

    if (!send_next_icmpmsg(pctx, icmpmsg))
        return false;

    while (PING_PROBE_LOOP) { // Main exit condition: interval elapsed.
        if (is_interrupted())
            break;
        else if (has_probe_interval_elapsed(pctx) || has_timeout_elapsed(pctx))
            break;

        const int   timeout_ms = CEIL(timespec_to_ms(get_remaining_timeout_time(pctx)));
        const int   interval_ms = CEIL(timespec_to_ms(get_remaining_probe_interval_time(pctx)));
        const int   poll_timeout_ms = timeout_ms > 0 ? MIN(interval_ms, timeout_ms) : interval_ms;
        printf("poll_timeout_ms: %d\n", poll_timeout_ms);
        errno = 0;
        if (poll(&pctx->io.pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return false;
        if (!poll_data_on_socket(pctx->io.pollset.revents))
            continue;
            
        if (is_interrupted())
            break;
        else if (has_probe_interval_elapsed(pctx) || has_timeout_elapsed(pctx))
            break;

        if (!process_probe_response(pctx, icmpmsg))
            return false;
    }

    return true;
}

static bool ping_linger(pingctx_t * pctx, const icmpmsg_t *ref_icmpmsg) {
    assert(pctx);
    assert(pctx->config.socket->fd >= 0 && pctx->config.dest.sockaddr_len > 0);
    assert(pctx->io.pollset.fd >= 0 && pctx->io.pollset.events == POLLIN);
    assert(pctx->io.msg.msg_iov && pctx->io.msg.msg_iovlen == 1);
    assert(should_linger(pctx));

    printf("Starting linger period.\n");

    while (PING_LINGER_LOOP) {
        if (is_interrupted())
            break;
        else if (has_received_all_responses(pctx) || has_probe_linger_elapsed(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = CEIL(timespec_to_ms(get_remaining_probe_linger_time(pctx)));
        if (poll(&pctx->io.pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return false;
        if (!poll_data_on_socket(pctx->io.pollset.revents))
            continue;

        if (is_interrupted())
            break;
        else if (has_probe_linger_elapsed(pctx))
            break;

        if (!process_probe_response(pctx, ref_icmpmsg))
            return false;
    }

    return true;
}

exit_codes_t    ping_host(pingctx_t *pctx) {
    assert(pctx);
    assert(pctx->config.socket->fd >= 0 && pctx->config.dest.sockaddr_len > 0);
    assert(pctx->io.pollset.fd >= 0 && pctx->io.pollset.events == POLLIN);
    assert(pctx->io.msg.msg_iov && pctx->io.msg.msg_iovlen == 1);

    icmpmsg_t   icmpmsg = {0};

    /* Init */
    init_icmpmsg(pctx, &icmpmsg);
    put_ping_init_line(pctx, &icmpmsg);
    pctx->state.timers.start_time = timespec_now();

    signal(SIGINT, sigint_handler);
    while (PING_MAIN_LOOP) {
        /* Exit conditions */
        if (is_interrupted())
            break;
        else if (has_sent_enough_probes(pctx))
            break;
        else if (has_timeout_elapsed(pctx))
            break;

        if (!ping_probe(pctx, &icmpmsg))
            return signal(SIGINT, SIG_DFL), EC_ERROR;   

        if (should_wait_for_interval(pctx))
            wait_until_next_probe_interval(pctx);
    }

    if (!has_timeout_elapsed(pctx) && should_linger(pctx))
        if (!ping_linger(pctx, &icmpmsg))
            return signal(SIGINT, SIG_DFL), EC_ERROR;

    put_ping_statistics(pctx);
    signal(SIGINT, SIG_DFL);
    return has_received_at_least_one_response(pctx) ? EC_SUCCESS : EC_NO_REPLY;
}
