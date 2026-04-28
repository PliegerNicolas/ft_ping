/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/30 00:28:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 01:37:06 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =========================== STATIC: UTILS ============================ * */

static inline bool  send_icmp_msg(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr) {
    const ssize_t   sent_bytes = sendto(
        pctx->socket->fd,
        icmpmsg_bldr->message,
        icmpmsg_bldr->message_len,
        0,
        (struct sockaddr*)&pctx->dest.sockaddr,
        pctx->dest.sockaddr_len
    );
    return sent_bytes >= 0;
}

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN | POLLERR));
}

static inline void  wait_until_next_probe_interval(const pingctx_t *pctx) {
    assert(pctx);
    const struct timespec   remaining_probe_interval_time = get_remaining_probe_interval_time(pctx);
    if (timespec_cmp(remaining_probe_interval_time, (struct timespec){0}) > 0)
        nanosleep(&remaining_probe_interval_time, NULL);
}

/* * ============================ STATIC: IMPL ============================ * */

static exit_codes_t handle_probe_response(
    pingctx_t *pctx,
    const icmpmsg_t *icmpmsg_bldr,
    struct msghdr *msg
) {
    assert(pctx);
    assert(icmpmsg_bldr && icmpmsg_bldr->message_len > 0 && icmpmsg_bldr->message_len <= ICMP_MAX_MESSAGE_SIZE);
    assert(msg && msg->msg_iov && msg->msg_iovlen == 1);

    const ssize_t   recv_bytes = recvmsg(pctx->socket->fd, msg, 0);
    if (recv_bytes < 0)
        return EC_ERROR;
    parse_msghdr_anciliary_data(pctx, msg); // Might set values in `pctx`.
    if (timespec_cmp(pctx->timers.last_received_probe_time, (struct timespec){0}) <= 0)
        pctx->timers.last_received_probe_time = timespec_now();

    const uint8_t   *recv_icmp_msg = msg->msg_iov[0].iov_base;
    size_t          recv_icmp_msg_len = (size_t)recv_bytes;
    const size_t    iphdr_size = get_iphdr_size(pctx->socket->ai_family);
    const size_t    expected_icmp_msg_len = icmpmsg_bldr->message_len;

    // Parse and strip the IP header. It is prepended for SOCK_RAW but not SOCK_DGRAM sockets.
    if (recv_icmp_msg_len == (expected_icmp_msg_len + iphdr_size)) {
        parse_iphdr_anciliary_data(pctx, recv_icmp_msg);
        recv_icmp_msg += iphdr_size;
        recv_icmp_msg_len -= iphdr_size;
    }

    if (recv_icmp_msg_len != expected_icmp_msg_len)
        return EC_ERROR;
    return parse_icmp_echo_response(pctx, icmpmsg_bldr, recv_icmp_msg, recv_icmp_msg_len);
}

static exit_codes_t ping_probe_loop(
    pingctx_t *pctx,
    const icmpmsg_t *icmpmsg_bldr,
    struct pollfd *pollset,
    struct msghdr *msg
) {
    assert(pctx);
    assert(icmpmsg_bldr);
    assert(pollset && pollset->fd >= 0 && pollset->events == POLLIN);
    assert(msg && msg->msg_iov && msg->msg_iovlen == 1);

    if (!send_icmp_msg(pctx, icmpmsg_bldr))
        return EC_ERROR;
    put_ping_send_line(pctx);
    pctx->timers.last_sent_probe_time = timespec_now();
    pctx->timers.last_received_probe_time = pctx->timers.last_sent_probe_time; // In case the response is received before we set `last_sent_probe_time` in the next lines.
    pctx->probes.sent += 1;

    while (1) {
        if (is_interrupted())
            return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;
        if (has_timeout_elapsed(pctx) || has_probe_linger_elapsed(pctx))
            return (pctx->probes.timed_out += 1), EC_NO_REPLY;

        const int   poll_timeout_ms = CEIL(timespec_to_ms(get_remaining_probe_linger_time(pctx)));
        errno = 0;
        if (poll(pollset, 1, poll_timeout_ms) < 0 && errno != EINTR) // EINTR means a signal was caught.
            return (pctx->probes.failed += 1), EC_ERROR;
        if (!poll_data_on_socket(pollset->revents))
            continue;

        if (is_interrupted())
            return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;
        if (has_timeout_elapsed(pctx) || has_probe_linger_elapsed(pctx))
            return (pctx->probes.timed_out += 1), EC_NO_REPLY;

        switch (handle_probe_response(pctx, icmpmsg_bldr, msg)) {
            case EC_SUCCESS:
                pctx->probes.received += 1;
                calc_rtt(pctx);
                return EC_SUCCESS;
            case EC_NO_REPLY:
                continue;
            default: // Including EC_ERROR.
                return (pctx->probes.failed += 1), EC_ERROR;
        }
    }
}

static exit_codes_t ping_main_loop(pingctx_t *pctx, icmpmsg_t *icmpmsg_bldr) {
    assert(pctx && pctx->socket->fd >= 0);
    assert(icmpmsg_bldr && icmpmsg_bldr->message_len > 0 && icmpmsg_bldr->message_len <= ICMP_MAX_MESSAGE_SIZE);

    struct pollfd   pollset = {
        .fd = pctx->socket->fd,
        .events = POLLIN,
        .revents = 0,
    };
    uint8_t         recvmsg_buffer[ICMP_MAX_MESSAGE_SIZE] = {0};
    uint8_t         ctrlmsg_buffer[ICMP_MSG_CONTROL_SIZE] = {0};
    struct msghdr   msg = {
        .msg_name = (struct sockaddr*)&pctx->dest.sockaddr,
        .msg_namelen = pctx->dest.sockaddr_len,
        .msg_iov = &(struct iovec){
            .iov_base = (void*)recvmsg_buffer,
            .iov_len = sizeof(recvmsg_buffer),
        },
        .msg_iovlen = 1,
        .msg_control = ctrlmsg_buffer,
        .msg_controllen = sizeof(ctrlmsg_buffer),
        .msg_flags = 0,
    };

    signal(SIGINT, sigint_handler);
    while(!is_interrupted()) {
        if (has_sent_enough_probes(pctx))
            break;
        if (has_timeout_elapsed(pctx))
            break;

        upsert_icmp_echo_request_builder(icmpmsg_bldr, pctx);

        const exit_codes_t  ecode = ping_probe_loop(pctx, icmpmsg_bldr, &pollset, &msg);
        switch (ecode) {
            case EC_SUCCESS:
                put_ping_reply_line(pctx);
                break;
            case EC_NO_REPLY:
                break;
            default:
                return ecode;
        }

        if (has_sent_enough_probes(pctx) || has_timeout_elapsed(pctx) || is_interrupted())
            break;

        if (pctx->mode_flood)
            continue;
        wait_until_next_probe_interval(pctx);
    }
    signal(SIGINT, SIG_DFL);

    put_ping_statistics(pctx);
    return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;
}

/* * ============================== EXTERNAL ============================== * */

/**
* 1: type
* 2: code
* 3-4: checksum
* 5-6: identifier
* 7-8: sequence number
*/

exit_codes_t    ping_run(pingctx_t *pctx) {
    assert(pctx);

    icmpmsg_t  icmpmsg_bldr = {0};

    init_icmp_echo_request_builder(&icmpmsg_bldr, pctx);
    put_ping_init_line(pctx);
    pctx->timers.start_time = timespec_now();
    return ping_main_loop(pctx, &icmpmsg_bldr);
}
