/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error_queue.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 01:09:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 01:17:12 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

static bool is_extended_err_cmsg(const struct cmsghdr *cmsg) {
    const bool  is_ipv4_err = cmsg->cmsg_level == IPPROTO_IP && cmsg->cmsg_type == IP_RECVERR;
    const bool  is_ipv6_err = cmsg->cmsg_level == IPPROTO_IPV6 && cmsg->cmsg_type == IPV6_RECVERR;

    return is_ipv4_err || is_ipv6_err;
}

static const struct sock_extended_err   *find_sock_extended_err(struct msghdr *msg) {
    struct cmsghdr  *cmsg = CMSG_FIRSTHDR(msg);

    while (cmsg && !is_extended_err_cmsg(cmsg))
        cmsg = CMSG_NXTHDR(msg, cmsg);

    if (!cmsg)
        return NULL;
    return (const struct sock_extended_err *)CMSG_DATA(cmsg);
}

/* * ============================== EXTERNAL ============================== * */

int receive_icmp_error_queue(pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    int handled_errors = 0;

    while (true) {
        union {
            struct cmsghdr  align;
            uint8_t         buffer[ICMP_MSG_CONTROL_SIZE];
        }               ctrl;
        struct iovec    iov = {
            .iov_base = pio->recv_buffer,
            .iov_len = pio->recv_buffer_length,
        };
        struct msghdr   msg = {
            .msg_iov = &iov,
            .msg_iovlen = 1,
            .msg_control = ctrl.buffer,
            .msg_controllen = sizeof(ctrl.buffer),
        };

        const ssize_t   rcvd_bytes = recvmsg(pio->socket->fd, &msg, MSG_ERRQUEUE | MSG_DONTWAIT);
        if (rcvd_bytes < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return handled_errors;
            if (errno == EINTR)
                continue;
            return ping_error(0, errno, "recvmsg failed"), -1;
        }

        const struct sock_extended_err  *ee = find_sock_extended_err(&msg);
        if (!ee)
            continue;

        // Local errors (e.g. EMSGSIZE) are already reported by the send() that failed.
        if (ee->ee_origin != SO_EE_ORIGIN_ICMP && ee->ee_origin != SO_EE_ORIGIN_ICMP6)
            continue;

        handled_errors++;

        if (!is_advisory_icmp_error(ee->ee_origin == SO_EE_ORIGIN_ICMP6 ? AF_INET6 : AF_INET, ee->ee_type))
            pctx->state.probes.icmp_errors++;
        put_ping_queued_icmp_error(pctx, pio, ee, pio->recv_buffer, (size_t)rcvd_bytes);
    }
}
