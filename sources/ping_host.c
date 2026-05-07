/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_host.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/30 00:28:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/07 14:54:20 by nplieger         ###   ########.fr       */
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

/* Main loop */

static inline bool  should_stop_pinging(const pingctx_t *pctx) {
    assert(pctx);
    const bool  common_conditions = is_interrupted();

    if (is_counting(pctx))
        return common_conditions || has_sent_all_probes(pctx);
    else
        return common_conditions || has_global_timeout_elapsed(pctx);
}

// static inline bool  should_exit_main_loop(const pingctx_t *pctx) {
//     assert(pctx);
//     const bool  common_conditions = is_interrupted();

//     if (is_counting(pctx)) {
//         return common_conditions
//             || has_sent_all_probes(pctx) && has_timeout_elapsed(pctx);
//     } else {
//         return common_conditions
//             || has_timeout_elapsed(pctx);
//     }
// }

// static inline bool  should_exit_main_loop(const pingctx_t *pctx) {
//     assert(pctx);
//     return is_interrupted()
//         || (is_counting(pctx) ? (has_sent_all_probes(pctx)) : (has_timeout_elapsed(pctx)));
// }

/* Probe loop */

static inline bool  should_stop_probing(const pingctx_t *pctx, const uint16_t curr_seqnum) {
    assert(pctx);
    const bool  common_conditions = is_interrupted();

    if (is_counting(pctx)) {
        return common_conditions
            || has_per_probe_timeout_elapsed(pctx)
            || has_sent_all_probes(pctx)
            || has_response_been_processed(pctx, curr_seqnum);
    } else {
        return common_conditions
            || has_global_timeout_elapsed(pctx);
    }
}

static inline int   set_probe_poll_timeout_ms(const pingctx_t *pctx) {
    assert(pctx);
    const int   timeout_ms = CEIL(timespec_to_ms(get_per_probe_timeout_remaining_time(pctx)));
    const int   interval_ms = CEIL(timespec_to_ms(get_current_interval_remaining_time(pctx)));
    return (is_counting(pctx) || timeout_ms == 0) ? interval_ms : MIN(interval_ms, timeout_ms);
}

/* Linger loop */

static inline bool  should_linger(const pingctx_t *pctx) {
    assert(pctx);
    return is_counting(pctx)
        && !is_interrupted()
        && (has_sent_all_probes(pctx) && !has_received_all_responses(pctx));
}

static inline bool  should_stop_lingering(const pingctx_t *pctx) {
    assert(pctx);
    assert(is_counting(pctx));
    return is_interrupted()
        || has_linger_window_elapsed(pctx)
        || has_received_all_responses(pctx);
}

static inline int   set_linger_poll_timeout_ms(const pingctx_t *pctx) {
    assert(pctx);
    return CEIL(timespec_to_ms(get_linger_remaining_time(pctx)));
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

    const uint16_t  curr_seqnum = extract_seqnum_from_icmpmsg(pctx, icmpmsg);

    while (PING_PROBE_LOOP) { // Main exit condition: interval elapsed.
        if (should_stop_probing(pctx, curr_seqnum))
            break;

        errno = 0;
        const int   poll_timeout_ms = set_probe_poll_timeout_ms(pctx);
        if (poll(&pctx->io.pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return false;
        if (!poll_data_on_socket(pctx->io.pollset.revents))
            continue;
            
        if (should_stop_probing(pctx, curr_seqnum))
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

    pctx->state.timers.linger_start_time = timespec_now();
    
    while (PING_LINGER_LOOP) {
        if (should_stop_lingering(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = set_linger_poll_timeout_ms(pctx);
        if (poll(&pctx->io.pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return false;
        if (!poll_data_on_socket(pctx->io.pollset.revents))
            continue;

        if (should_stop_lingering(pctx))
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
        if (should_stop_pinging(pctx))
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
