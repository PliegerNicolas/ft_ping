/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/30 00:28:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/12 19:01:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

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

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_probe_loop(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr) {
    assert(pctx);
    assert(icmpmsg_bldr);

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
    struct pollfd   pollset = {
        .fd = pctx->socket->fd,
        .events = POLLIN,
        .revents = 0,
    };
    
    // send ICMP request
    pctx->stats.last_sent_probe_time = now();
    if (!send_icmp_msg(pctx, icmpmsg_bldr))
        return EC_ERROR;
    pctx->probes.sent += 1;
    pctx->stats.last_received_probe_time = (struct timespec){0};
    
    while(42) {
        const int   linger_until = ping_linger_time_left_ms(pctx);

        // Failure conditions.
        if (ping_timed_out(pctx) || linger_until <= 0) {
            return (pctx->probes.timed_out += 1), EC_NO_REPLY;
        }
        // Neutral conditions.
        if (probing_stopped_manually())
            return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;

        if (poll(&pollset, 1, linger_until) < 0) {
            if (errno == EINTR) { // We have to do this because we have a custom SIGINT handler.
                g_stop_probing = true;
            } else {
                return (pctx->probes.failed += 1), EC_ERROR;
            }
        }
        
        if (!poll_data_on_socket(pollset.revents))
            continue;

        const ssize_t   recv_result = recvmsg(pctx->socket->fd, &msg, 0);
        if (recv_result < 0)
            return (pctx->probes.failed += 1), EC_ERROR;

        pctx->stats.last_received_probe_time = (struct timespec){0};
        parse_msghdr_anciliary_data(pctx, &msg);
        if (pctx->stats.last_received_probe_time.tv_sec == 0)
            pctx->stats.last_received_probe_time = now();

        const size_t    recv_bytes = (size_t)recv_result;
        const size_t    expected_icmp_msg_len = icmpmsg_bldr->message_len;
        const size_t    iphdr_size = get_iphdr_size(pctx->socket->ai_family);
        const uint8_t   *recv_icmp_msg = msg.msg_iov[0].iov_base;
        size_t          recv_icmp_msg_len = recv_bytes;

        if (recv_icmp_msg_len == (expected_icmp_msg_len + iphdr_size)) {
            parse_iphdr_anciliary_data(pctx, recv_icmp_msg);
            // Strip the IP header. It is pretended for SOCK_RAW but not SOCK_DGRAM sockets.
            recv_icmp_msg += iphdr_size;
            recv_icmp_msg_len -= iphdr_size;
        } else if (recv_icmp_msg_len != expected_icmp_msg_len) {
            return (pctx->probes.failed += 1), EC_ERROR;
        }
        
        switch (parse_icmp_echo_response(pctx, icmpmsg_bldr, recv_icmp_msg, recv_icmp_msg_len)) {
            case EC_SUCCESS:
                pctx->probes.received += 1;
                update_stats(pctx);
                return EC_SUCCESS;
            case EC_NO_REPLY:
                continue;
            default: // Including EC_ERROR.
                return (pctx->probes.failed += 1), EC_ERROR;
        }
    }
}

/**
* 1: type
* 2: code
* 3-4: checksum
* 5-6: identifier
* 7-8: sequence number
*/

exit_codes_t    ping_main_loop(pingctx_t *pctx, icmpmsg_t *icmpmsg_bldr) {
    assert(pctx);
    assert(icmpmsg_bldr);

    put_ping_init_line(pctx);

    pctx->stats.start_time = now();
    signal(SIGINT, sigint_handler);
    while(42) {
        if (enough_probes_sent(pctx) || ping_timed_out(pctx) || probing_stopped_manually())
            break;

        upsert_icmp_echo_request_builder(icmpmsg_bldr, pctx);
        const exit_codes_t  ecode = ping_probe_loop(pctx, icmpmsg_bldr);
        if (ecode != EC_SUCCESS)
            return ecode; // not sure
        put_ping_reply_line(pctx);

        sleep(1);
    }
    signal(SIGINT, SIG_DFL);
    put_ping_statistics(pctx);
    return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;
}

exit_codes_t    ping_run(pingctx_t *pctx) {
    assert(pctx);

    icmpmsg_t  icmpmsg_bldr = {0};

    init_icmp_echo_request_builder(&icmpmsg_bldr, pctx);
    return ping_main_loop(pctx, &icmpmsg_bldr);
}
