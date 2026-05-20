/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_loop.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/18 20:01:41 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/20 12:28:39 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN | POLLERR));
}

static bool process_rcvd_ip_packet(pingctx_t *pctx, pingio_t *pio, const req_t *reference_req, resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(reference_req);
    assert(resp);

    const ssize_t   rcvd_bytes_or_error = recvmsg(pio->socket->fd, &pio->msghdr, 0);
    if (rcvd_bytes_or_error < 0) {
        if (errno == EINTR)
            return true; // If a signal was caught, we just ignore the error and try again.
        return ping_error(0, errno, "recvmsg failed"), false;
    }

    const struct timespec   fallback_rcvd_time = timespec_now();

    ip_packet_buffer_t      *rcvd_buffer = (ip_packet_buffer_t *)pio->recv_buffer;
    const size_t            rcvd_bytes = (size_t)rcvd_bytes_or_error;

    if (rcvd_bytes > IP_MAX_PACKET_SIZE)
        return true; // We ignore packets that are extraneous (do not fit in the given buffer).

    resp->ops.process(resp, rcvd_buffer, rcvd_bytes);

    printf("============================================\n"); // TMP

    //TMP
    const icmpXhdr_t    icmp4hdr = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length);
    if (icmp4hdr.type == ICMP_ECHO) {
        printf("Skipping echo request\n");
        return true;
    }

    printf("[DEBUG] Rcvd_bytes: %zu\n", rcvd_bytes); // TMP
    printf("[DEBUG] Total IP packet size: %zu bytes\n", resp->ip_packet_length); // TMP
    printf("[DEBUG] ICMP message size: %zu bytes\n", resp->icmp_message_length); // TMP

    printf("[DEBUG] is_well_formed: %s\n", resp->ops.is_well_formed(resp, reference_req) ? "true" : "false"); // TMP

    if (!resp->ops.is_well_formed(resp, reference_req)) {
        pctx->state.probes.corruptions++;
        return true; // We ignore malformed packets and keep going.
    }

    printf("[DEBUG] is_solicited: %s\n", resp->ops.is_solicited(resp, reference_req) ? "true" : "false"); // TMP

    if (!resp->ops.is_solicited(resp, reference_req)) {
        pctx->state.probes.errors++;
        return true; // We ignore unsolicited packets and keep going.
    }

    // parse_msghdr_anciliary_data(pctx, &icmpresp);
    // parse_iphdr_anciliary_data(pctx, &iphdr, &icmpresp);
    // if (timespec_cmp(icmpresp.timers.rcvd_time, TIMESPEC_ZERO) == 0)
    //     icmpresp.timers.rcvd_time = recv_time;
    // if (icmpresp.overlay.payload_timestamp)
    //     memcpy(&icmpresp.timers.sent_time, icmpresp.overlay.payload_timestamp, sizeof(struct timespec));
    // // else map to a local history if we build one ?

    // TODO: handle anciliary data here ?
    
    // Fallback timespecs if not provided by the response payload or anciliary data.
    if (timespec_cmp(resp->timers.rcvd_time, TIMESPEC_ZERO) <= 0)
        resp->timers.rcvd_time = fallback_rcvd_time;


    pctx->state.probes.received++;
    pctx->ops.upsert_rtt(pctx, resp);

    return true;
}

static bool process_preloaded_requests(pingctx_t *pctx, pingio_t *pio, req_t *req) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(req);

    while (true) {
        if (is_interrupted() || !pctx->ops.should_preload_requests(pctx) || pctx->ops.has_global_timeout_elapsed(pctx))
            break;
        if (pctx->ops.has_sent_all_expected_requests(pctx))
            break;

        req->ops.upsert(req);
        if (!req->ops.send(req, pctx, pio))
            return false;
    }

    return true;
}

static bool process_request_interval(pingctx_t *pctx, pingio_t *pio, req_t *req, resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(req);
    assert(resp);

    req->ops.upsert(req);
    if (!req->ops.send(req, pctx, pio))
        return false;

    while (true) {
        if (is_interrupted() || pctx->ops.has_global_timeout_elapsed(pctx))
            break;
        if (pctx->ops.has_pacing_interval_elapsed(pctx) || pctx->ops.has_received_all_expected_responses(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = CEIL(pctx->ops.get_remaining_pacing_interval_ms(pctx));
        if (poll(&pio->pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return ping_error(0, errno, "poll failed"), false;
        if (!poll_data_on_socket(pio->pollset.revents))
            continue;
        
        if (!process_rcvd_ip_packet(pctx, pio, req, resp))
            return false;
    }

    return true;
}

static bool process_linger_period(pingctx_t * pctx, pingio_t *pio, const req_t *reference_req, resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(reference_req);
    assert(resp);

    if (pctx->ops.has_received_all_expected_responses(pctx))
        return true;
    if (!pctx->ops.has_sent_at_least_one_request(pctx) || timespec_cmp(resp->timers.sent_time, TIMESPEC_ZERO) <= 0)
        return true;

    pctx->ops.upsert_linger_period_timer(pctx);

    while (true) {
        if (is_interrupted())
            break;
        if (pctx->ops.has_linger_period_elapsed(pctx) || pctx->ops.has_received_all_expected_responses(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = CEIL(pctx->ops.get_remaining_linger_period_ms(pctx));
        if (poll(&pio->pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return ping_error(0, errno, "poll failed"), false;
        if (!poll_data_on_socket(pio->pollset.revents))
            continue;

        if (!process_rcvd_ip_packet(pctx, pio, reference_req, resp))
            return false;
    }

    return true;
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_loop(pingctx_t *pctx, pingio_t *pio) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    req_t   req = new_request(pio->socket);
    if (errno == EAFNOSUPPORT)
        return ping_error(0, errno, "Failed request creation."), EC_ERROR;
    resp_t  resp = new_response(pio->socket);
    if (errno == EAFNOSUPPORT)
        return ping_error(0, errno, "Failed response creation."), EC_ERROR;

    req.ops.init(&req, pctx);
    put_ping_initialization_message(pctx, pio, &req);
    pctx->ops.upsert_global_timeout_timer(pctx);

    signal(SIGINT, sigint_handler);

    if (pctx->ops.should_preload_requests(pctx))
        if (!process_preloaded_requests(pctx, pio, &req))
            return signal(SIGINT, SIG_DFL), EC_ERROR;

    while (true) {
        if (is_interrupted())
            break;
        if (pctx->ops.has_global_timeout_elapsed(pctx) || pctx->ops.has_sent_all_expected_requests(pctx))
            break;

        if (!process_request_interval(pctx, pio, &req, &resp))
            return signal(SIGINT, SIG_DFL), EC_ERROR;
    }

    if (!process_linger_period(pctx, pio, &req, &resp))
        return signal(SIGINT, SIG_DFL), EC_ERROR;

    signal(SIGINT, SIG_DFL);

    put_ping_statistics(pctx, pio);
    return pctx->ops.has_received_at_least_one_response(pctx) ? EC_SUCCESS : EC_NO_REPLY;
}

// /* ************************************************************************** */
// /*                                                                            */
// /*                                                        :::      ::::::::   */
// /*   ping_loop.c                                        :+:      :+:    :+:   */
// /*                                                    +:+ +:+         +:+     */
// /*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
// /*                                                +#+#+#+#+#+   +#+           */
// /*   Created: 2026/05/15 18:45:00 by nplieger          #+#    #+#             */
// /*   Updated: 2026/05/18 20:01:30 by nplieger         ###   ########.fr       */
// /*                                                                            */
// /* ************************************************************************** */

// # include "ping.h"

// # define PING_MAIN_LOOP (1)

// /* * =============================== STATIC =============================== * */

// /* POLL */

// static inline bool  poll_data_on_socket(const int poll_revents) {
//     return (poll_revents & (POLLIN | POLLERR));
// }

// static inline int   set_probe_poll_timeout_ms(const pingctx_t *pctx) {
//     ASSERT_PCTX(pctx);
//     return CEIL(timespec_to_ms(get_current_interval_remaining_time(pctx)));
// }

// static inline int   set_linger_poll_timeout_ms(const pingctx_t *pctx) {
//     ASSERT_PCTX(pctx);
//     return CEIL(timespec_to_ms(get_linger_remaining_time(pctx)));
// }

// /* LOOP CONDITIONS */

// static inline bool  should_preload(const pingctx_t *pctx) {
//     ASSERT_PCTX(pctx);
//     return !is_interrupted() && !has_global_timeout_elapsed(pctx) && is_preloaded(pctx);
// }

// static inline bool  should_probe(const pingctx_t *pctx) {
//     ASSERT_PCTX(pctx);
//     return !is_interrupted() && !has_global_timeout_elapsed(pctx) && !has_sent_all_probes(pctx);
// }

// static inline bool  should_process_responses(const pingctx_t *pctx) {
//     ASSERT_PCTX(pctx);
//     return !is_interrupted() && !has_global_timeout_elapsed(pctx) && !has_current_interval_elapsed(pctx) && !has_received_all_responses(pctx);
// }

// static inline bool  should_linger_for_late_responses(const pingctx_t *pctx) {
//     ASSERT_PCTX(pctx);
//     const bool  has_pending_responses = has_sent_all_probes(pctx) && !has_received_all_responses(pctx);
//     return !is_interrupted() && has_pending_responses;
// }

// /* * ============================== EXTERNAL ============================== * */

// /* RESPONSE */

// bool    ping_process_response(pingctx_t *pctx, pingio_t *pio, resp_t *resp, const req_t *reference_req) {
//     ASSERT_RESPONSE(resp);
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);

//     resp->ops.clear(resp);

//     const ssize_t   recv_bytes = recvmsg(pio->socket->fd, &pio->msghdr, 0); // What options
//     if (recv_bytes < 0) {
//         if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
//             return true;
//         return ping_error(0, errno, "recvmsg failed"), false;
//     }

//     const struct timespec   fallback_rcvd_time = timespec_now();

//     uint8_t         *rcvd_buffer = pio->msghdr.msg_iov[0].iov_base;
//     const size_t    rcvd_bytes = (size_t)recv_bytes;

//     resp->ops.clear(resp);
//     if (!rcvd_buffer || !(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE))
//         return true;
//     resp->ops.process(resp, rcvd_buffer, rcvd_bytes);
    
//     // parsemsghdr
//     // parseiphdr
//     if (timespec_cmp(resp->state.timers.sent_time, TIMESPEC_ZERO) <= 0)
//         resp->state.timers.sent_time = TIMESPEC_ZERO; // TODO set to msghdr extracted one.
//     if (timespec_cmp(resp->state.timers.rcvd_time, TIMESPEC_ZERO) <= 0)
//         resp->state.timers.rcvd_time = fallback_rcvd_time;  // TODO set to msghdr extracted one.

//     resp->state.is_well_formed = resp->ops.is_well_formed(resp, reference_req, pctx);
//     if (!resp->state.is_well_formed)
//         return (pctx->state.probes.corruptions++), true;

//     resp->state.is_solicited = resp->ops.is_solicited(resp, pctx, pio);
//     if (!resp->state.is_solicited)
//         return true;

//     if (!resp->ops.is_echo_reply(resp))
//         pctx->state.probes.errors++;

//     resp->state.is_duplicate = resp->ops.is_duplicate(resp, pio);
//     resp->ops.mark_as_received(resp, pio);

//     put_ping_response(pctx, pio, resp);
//     return true;
// }

// /* PING SUB-LOOPS */

// bool    ping_preload(pingctx_t *pctx, pingio_t *pio, req_t *req) {
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);
//     ASSERT_REQUEST(req);

//     while (!is_interrupted() && !has_global_timeout_elapsed(pctx) && !is_preloaded(pctx)) {
//         if (!req->ops.send_next_probe(req, pctx, pio))
//             return false;
//     }

//     return true;
// };

// bool    ping_probe(pingctx_t *pctx, pingio_t *pio, req_t *req, resp_t *resp) {
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);
//     ASSERT_REQUEST(req);
//     ASSERT_RESPONSE(resp);

//     struct pollfd   pollset = pio->pollset;

//     if (!req->ops.send_next_probe(req, pctx, pio))
//         return false;

//     while (should_process_responses(pctx)) {
//         errno = 0;
//         const int   poll_timeout_ms = set_probe_poll_timeout_ms(pctx);
//         if (poll(&pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
//             return ping_error(0, errno, "poll failed"), false;
//         if (!poll_data_on_socket(pollset.revents))
//             continue;

//         if (!ping_process_response(pctx, pio, resp, req))
//             return false;
//     }

//     return true;
// };

// bool    ping_linger(pingctx_t *pctx, pingio_t *pio, const req_t *req, resp_t *resp) {
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);
//     ASSERT_RESPONSE(resp);

//     struct pollfd   pollset = pio->pollset;

//     while (!is_interrupted() && !has_linger_window_elapsed(pctx) && !has_received_all_responses(pctx)) {
//         errno = 0;
//         const int   poll_timeout_ms = set_linger_poll_timeout_ms(pctx);
//         if (poll(&pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
//             return ping_error(0, errno, "poll failed"), false;
//         if (!poll_data_on_socket(pollset.revents))
//             continue;

//         if (!ping_process_response(pctx, pio, resp, req))
//             return false;
//     }

//     return true;
// };

// /* MAIN PING LOOP */

// exit_codes_t    ping_loop(pingctx_t *pctx, pingio_t *pio) {
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);

//     req_t   req = {0};
//     resp_t  resp = {0};

//     set_request_ops(&req, pio->socket);
//     if (errno == EAFNOSUPPORT)
//         return ping_error(0, errno, "req.set_request_ops"), EC_ERROR;

//     set_response_ops(&resp, pio->socket);
//     if (errno == EAFNOSUPPORT)
//         return ping_error(0, errno, "req.set_response_ops"), EC_ERROR;

//     // INIT
//     req.ops.init(&req, pctx);
//     put_ping_initialization_message(pctx, pio, &req);
//     pctx->state.timers.start_time = timespec_now();

//     // PING LOOP - START
//     signal(SIGINT, sigint_handler);
//     if (should_preload(pctx))
//         if (!ping_preload(pctx, pio, &req))
//             return signal(SIGINT, SIG_DFL), EC_ERROR;
//     while (should_probe(pctx))
//         if (!ping_probe(pctx, pio, &req, &resp))
//             return signal(SIGINT, SIG_DFL), EC_ERROR;
//     if (should_linger_for_late_responses(pctx) && !has_global_timeout_elapsed(pctx))
//         if (!ping_linger(pctx, pio, &req, &resp))
//             return signal(SIGINT, SIG_DFL), EC_ERROR;
//     signal(SIGINT, SIG_DFL);
//     // PING LOOP - END

//     put_ping_statistics(pctx, pio);
//     return has_received_at_least_one_response(pctx) ? EC_SUCCESS : EC_NO_REPLY;
// }
