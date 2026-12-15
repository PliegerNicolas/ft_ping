/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_loop.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/18 20:01:41 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 01:09:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN));
}

static inline bool  poll_error_on_socket(const int poll_revents) {
    return (poll_revents & (POLLERR));
}

static int  to_poll_timeout_ms(const pingctx_t *pctx, const double ms) {
    const double    capped_ms = MIN(ms, pctx->ops.get_remaining_global_timeout_ms(pctx));
    return capped_ms >= INT_MAX ? INT_MAX : CEIL(capped_ms);
}

static bool process_rcvd_ip_packet(pingctx_t *pctx, pingio_t *pio, const req_t *reference_req, resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(reference_req);
    assert(resp);

    netaddr_t   sender = {0};

    pio->msghdr.msg_name = &sender.sockaddr;
    pio->msghdr.msg_namelen = sizeof(sender.sockaddr);
    pio->msghdr.msg_controllen = pio->ctrl_buffer_length;
    pio->msghdr.msg_flags = 0;

    errno = 0;
    const ssize_t   rcvd_bytes_or_error = recvmsg(pio->socket->fd, &pio->msghdr, MSG_DONTWAIT);
    sender.sockaddr_len = pio->msghdr.msg_namelen;
    pio->msghdr.msg_name = NULL; // Don't keep a pointer to this stack frame.
    pio->msghdr.msg_namelen = 0;
    if (rcvd_bytes_or_error < 0) {
        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
            return true; // A signal, or nothing left to read after poll(): try again.

        // An ICMP error that arrived after poll() makes recvmsg() fail: it waits in the error queue.
        const int   recv_errno = errno;
        const int   handled_errors = receive_icmp_error_queue(pctx, pio);
        if (handled_errors > 0)
            return true;
        if (handled_errors == 0)
            ping_error(0, recv_errno, "recvmsg failed");
        return false;
    }

    const struct timespec   fallback_rcvd_time = timespec_now();

    ippkt_t         *rcvd_buffer = (ippkt_t *)pio->recv_buffer;
    const size_t    rcvd_bytes = (size_t)rcvd_bytes_or_error;

    if (rcvd_bytes > IP_MAX_PACKET_SIZE)
        return true; // We ignore packets that are extraneous (do not fit in the given buffer. This should never occur...).

    resp->ops.process(resp, &rcvd_buffer, rcvd_bytes);
    resp->sender = sender;

    const validity_t    validity = resp->ops.is_well_formed(resp, reference_req);
    if (validity == IS_CORRUPTED) {
        // Raw sockets see every ICMP packet of the host.
        if (is_same_ip(&sender, pio->dest.addr))
            pctx->state.probes.corruptions++;
        return true;
    }
    else if (validity == IS_MAL_FORMED)
        return true;

    const solicitation_t    solicitation = resp->ops.is_solicited(resp, reference_req, pio);
    if (solicitation == IS_SOLICITED_ERROR && !is_advisory_icmp_error(pio->socket->ai_family, resp->map.icmp.header[0]))
        pctx->state.probes.icmp_errors++;
    else if (solicitation == IS_UNSOLICITED)
        return true;

    parse_msghdr_anciliary_data(pio, resp);
    // Set sent_time based on the embedded timespec from the ICMP payload.
    if (resp->ops.has_echo_reply_type(resp) && resp->map.icmp.success_payload.timespec) // TODO: as fallback: could build a local circular buffer for historic data mapping.
        memcpy(&resp->timers.sent_time, resp->map.icmp.success_payload.timespec, sizeof(struct timespec));
    // Set default rcvd_time if not retrieves from anciliary data.
    if (timespec_cmp(resp->ancillary_data.packet_rcvd_time, TIMESPEC_ZERO) <= 0)
        resp->ancillary_data.packet_rcvd_time = fallback_rcvd_time;
    resp->timers.rcvd_time = resp->ancillary_data.packet_rcvd_time;

    if (solicitation == IS_SOLICITED) {
        if (pio->ops.already_received(pio, resp)) {
            resp->ancillary_data.is_duplicate = true;
            pctx->state.probes.duplicates++;
        } else {
            pctx->state.probes.received++;
            pctx->ops.upsert_rtt_stddev(pctx, resp);
            pio->ops.mark_received(pio, resp); 
        }   
    }

    put_ping_response(pctx, pio, resp, reference_req);
    return true;
}

static bool send_next_request(pingctx_t *pctx, pingio_t *pio, req_t *req) {
    req->ops.upsert(req);
    pio->ops.unmark_received(pio, req->ops.parse_icmphdr(req->map.icmp.header, req->icmp_msg_length).seqnum);
    return req->ops.send(req, pctx, pio);
}

static bool process_preloaded_requests(pingctx_t *pctx, pingio_t *pio, req_t *req) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(req);

    if (!pctx->ops.should_preload_requests(pctx))
        return true;

    while (true) {
        if (is_interrupted() || !pctx->ops.should_preload_requests(pctx) || pctx->ops.has_global_timeout_elapsed(pctx))
            break;
        if (pctx->ops.has_sent_all_expected_requests(pctx))
            break;

        if (!send_next_request(pctx, pio, req))
            return false;
    }

    return true;
}

static bool process_request_interval(pingctx_t *pctx, pingio_t *pio, req_t *req, resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(req);
    assert(resp);

    struct pollfd   pollset = pio->pollset; // Set to satisfy fsanitize with -O2 or -O3 optimization.

    if (!send_next_request(pctx, pio, req))
        return false;

    // Drains the socket before the next send, even with no interval left (-i 0, flood): else replies pile up and get dropped.
    while (true) {
        if (is_interrupted() || pctx->ops.has_global_timeout_elapsed(pctx))
            break;
        if (pctx->ops.has_received_all_expected_responses(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = to_poll_timeout_ms(pctx, pctx->ops.get_remaining_pacing_interval_ms(pctx));
        if (poll(&pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return ping_error(0, errno, "poll failed"), false;
        if (poll_error_on_socket(pollset.revents) && receive_icmp_error_queue(pctx, pio) < 0)
            return false;
        const bool  has_data = poll_data_on_socket(pollset.revents);
        if (has_data && !process_rcvd_ip_packet(pctx, pio, req, resp))
            return false;

        if (!has_data && pctx->ops.has_pacing_interval_elapsed(pctx))
            break;
    }

    return true;
}

static bool process_linger_period(pingctx_t * pctx, pingio_t *pio, const req_t *reference_req, resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(reference_req);
    assert(resp);

    if (is_interrupted() || pctx->ops.has_global_timeout_elapsed(pctx))
        return true;
    if (!pctx->ops.has_sent_all_expected_requests(pctx) && pctx->ops.has_received_all_expected_responses(pctx))
        return true;

    struct pollfd   pollset = pio->pollset; // Set to satisfy fsanitize with -O2 or -O3 optimization.

    pctx->ops.upsert_linger_period_timer(pctx);

    while (true) {
        if (is_interrupted() || pctx->ops.has_global_timeout_elapsed(pctx))
            break;
        if (pctx->ops.has_linger_period_elapsed(pctx) || pctx->ops.has_received_all_expected_responses(pctx))
            break;

        errno = 0;
        const int   poll_timeout_ms = to_poll_timeout_ms(pctx, pctx->ops.get_remaining_linger_period_ms(pctx));
        if (poll(&pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return ping_error(0, errno, "poll failed"), false;
        if (poll_error_on_socket(pollset.revents) && receive_icmp_error_queue(pctx, pio) < 0)
            return false;
        if (!poll_data_on_socket(pollset.revents))
            continue;

        if (!process_rcvd_ip_packet(pctx, pio, reference_req, resp))
            return false;
    }

    return true;
}

static exit_codes_t exit_ping_loop(const exit_codes_t ecode, req_t *req, resp_t *resp) {
    signal(SIGINT, SIG_DFL);

    if (req)
        del_request(req);
    if (resp)
        del_response(resp);

    return ecode;
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_loop(pingctx_t *pctx, pingio_t *pio) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    errno = 0;
    req_t   req = new_request(pio->socket, pctx);
    if (errno)
        return ping_error(0, errno, "Failed request creation."), exit_ping_loop(EC_ERROR, &req, NULL);
    errno = 0;
    resp_t  resp = new_response(pio->socket);
    if (errno)
        return ping_error(0, errno, "Failed response creation."), exit_ping_loop(EC_ERROR, &req, &resp);

    // printf("ai_family: %d\n", pio->socket->ai_family);
    // printf("ai_protocol: %d\n", pio->socket->ai_protocol);
    // printf("ai_socktype: %d\n", pio->socket->ai_socktype);

    if (!req.ops.init(&req, pctx))
        return ping_error(0, 0, "Failed request initialization."), exit_ping_loop(EC_ERROR, &req, &resp);
    put_ping_initialization_message(pctx, pio, &req);
    pctx->ops.upsert_global_timeout_timer(pctx);

    signal(SIGINT, sigint_handler);

    if (!process_preloaded_requests(pctx, pio, &req))
        return exit_ping_loop(EC_ERROR, &req, &resp);

    while (true) {
        if (is_interrupted())
            break;
        if (pctx->ops.has_global_timeout_elapsed(pctx) || pctx->ops.has_sent_all_expected_requests(pctx))
            break;
        if (pctx->ops.has_received_all_expected_responses(pctx))
            break;

        if (!process_request_interval(pctx, pio, &req, &resp))
            return exit_ping_loop(EC_ERROR, &req, &resp);
    }

    if (!process_linger_period(pctx, pio, &req, &resp))
        return exit_ping_loop(EC_ERROR, &req, &resp);

    put_ping_statistics(pctx, pio);
    return exit_ping_loop(pctx->ops.has_received_at_least_one_response(pctx) ? EC_SUCCESS : EC_NO_REPLY, &req, &resp);
}
