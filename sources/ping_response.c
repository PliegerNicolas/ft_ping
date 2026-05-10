/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_response.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/06 07:19:16 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/10 12:01:00 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static inline bool  does_expect_iphdr(const pingctx_t *pctx) {
    return pctx && pctx->config.socket->ai_socktype == SOCK_RAW;
}

static inline size_t    get_expected_iphdr_length(const pingctx_t *pctx) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    return does_expect_iphdr(pctx) ? get_iphdr_size(pctx->config.socket->ai_family) : 0;    
}

static void record_icmpresp_response(pingctx_t *pctx, icmpresp_t *icmpresp) {
    assert(pctx);
    assert(icmpresp);

    const uint16_t  seqnum = extract_seqnum_from_icmpresp(pctx, icmpresp);

    if (RCVD_BITMAP_BIT_ISSET(pctx->history.rcvd_bitmap, seqnum))
        icmpresp->state.is_duplicate = true;
    else
        RCVD_BITMAP_BIT_SET(pctx->history.rcvd_bitmap, seqnum);
}

/* * ============================== EXTERNAL ============================== * */

bool    process_probe_response(pingctx_t *pctx, const icmpmsg_t *ref_icmpmsg) {
    assert(pctx);
    assert(pctx->config.socket->fd >= 0 && pctx->config.dest.sockaddr_len > 0);
    assert(pctx->io.pollset.fd >= 0 && pctx->io.pollset.events == POLLIN);
    assert(pctx->io.msg.msg_iov && pctx->io.msg.msg_iovlen == 1);
    assert(ref_icmpmsg && (ref_icmpmsg->length >= ICMP_MIN_MESSAGE_SIZE && ref_icmpmsg->length < ICMP_MAX_MESSAGE_SIZE));

    const ssize_t   recv_bytes = recvmsg(pctx->config.socket->fd, &pctx->io.msg, 0);
    if (recv_bytes < 0) {
        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
            return true;
        return ping_error(0, errno, "recvmsg failed"), false;
    }
    const struct timespec   recv_time = timespec_now();

    const size_t            recvmsg_length = (size_t)recv_bytes;
    const size_t            exp_icmpmsg_length = ref_icmpmsg->length;
    const size_t            exp_iphdr_length = get_expected_iphdr_length(pctx);
    const size_t            exp_resp_length = exp_icmpmsg_length + exp_iphdr_length;

    if (recvmsg_length != exp_resp_length)
        return false;

    /** @note If `iphdr` not defined, it's size is `0` but a valid `ptr` is still provided. */
    const iphdr_t           iphdr = {
        .header = pctx->io.msg.msg_iov[0].iov_base,
        .header_len = exp_iphdr_length
    };

    uint8_t                 *icmpresp_body = pctx->io.msg.msg_iov[0].iov_base + iphdr.header_len;
    const size_t            icmpresp_length = recvmsg_length - iphdr.header_len;
    icmpresp_t              icmpresp = build_icmpresp(pctx, ref_icmpmsg, icmpresp_body, icmpresp_length);

    parse_msghdr_anciliary_data(pctx, &icmpresp);
    parse_iphdr_anciliary_data(pctx, &iphdr, &icmpresp);
    if (timespec_cmp(icmpresp.timers.rcvd_time, TIMESPEC_ZERO) == 0)
        icmpresp.timers.rcvd_time = recv_time;
    if (icmpresp.overlay.payload_timestamp)
        icmpresp.timers.sent_time = *((struct timespec*)icmpresp.overlay.payload_timestamp);
    // else map to a local history if we build one ???
    
    validate_icmpresp(pctx, ref_icmpmsg, &icmpresp);

    if (icmpresp.state.is_valid) {
        record_icmpresp_response(pctx, &icmpresp);

        if (icmpresp.state.is_duplicate) {
            pctx->state.probes.duplicats += 1;
        } else {
            pctx->state.probes.received += 1;
            calc_rtt(pctx, &icmpresp);
        }
    } else {
        pctx->state.probes.invalid += 1;
    }

    put_ping_response_line(pctx, &icmpresp, &iphdr);
    return true;
}
