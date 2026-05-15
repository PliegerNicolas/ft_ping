/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_response.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/06 07:19:16 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 19:06:12 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static inline void  mark_as_received(pingctx_t *pctx, icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_well_formed && icmpresp->state.is_authentic);
    RCVD_BITMAP_BIT_SET(pctx->history.rcvd_bitmap, extract_icmp_seqnum_from_icmpresp(pctx, icmpresp));
}

/* * ============================== EXTERNAL ============================== * */

bool    process_probe_response(pingctx_t *pctx, const icmpmsg_t *ref_icmpmsg) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(ref_icmpmsg);

    const ssize_t   recv_bytes = recvmsg(pctx->config.socket->fd, pctx->io.msghdr, 0);
    if (recv_bytes < 0) {
        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
            return true;
        return ping_error(0, errno, "recvmsg failed"), false;
    }
    
    const struct timespec   recv_time = timespec_now();

    uint8_t                 *recvmsg_buf = pctx->io.msghdr->msg_iov[0].iov_base;
    const size_t            recvmsg_length = (size_t)recv_bytes;

    const iphdr_t           iphdr = build_iphdr(pctx, recvmsg_buf, recvmsg_length);
    const size_t            iphdr_offset = iphdr.header_len + iphdr.options_len;

    uint8_t                 *icmpresp_body = recvmsg_buf + iphdr_offset;
    const size_t            icmpresp_length = recvmsg_length > iphdr_offset ? recvmsg_length - iphdr_offset : 0;
        
    icmpresp_t              icmpresp = build_icmpresp(pctx, icmpresp_body, icmpresp_length);

    parse_iphdr_anciliary_data(pctx, &iphdr, &icmpresp);
    parse_msghdr_anciliary_data(pctx, &icmpresp);
    if (timespec_cmp(icmpresp.timers.rcvd_time, TIMESPEC_ZERO) == 0)
        icmpresp.timers.rcvd_time = recv_time;
    if (icmpresp.overlay.payload_timestamp)
        memcpy(&icmpresp.timers.sent_time, icmpresp.overlay.payload_timestamp, sizeof(struct timespec));
    // else map to a local history if we build one ?

    validate_icmpresp(pctx, ref_icmpmsg, &icmpresp);

    if (!icmpresp.state.is_well_formed)
        return true;

    if (!icmpresp.state.is_authentic)
        return (pctx->state.probes.invalid += 1), true;

    if (is_unsolicited_reply(pctx, &icmpresp))
        return true;

    if (icmpresp.state.is_duplicate) {
        pctx->state.probes.duplicats += 1;
    } else if (is_echo_reply(pctx, &icmpresp)) {
        pctx->state.probes.received += 1;
        mark_as_received(pctx, &icmpresp);
        upsert_rtt(pctx, &icmpresp);
    }

    put_ping_response(pctx, &iphdr, &icmpresp);
    return true;
}
