/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   auciliary_data.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:55:48 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 23:41:38 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping_iphdr.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    parse_msghdr_anciliary_data(pingctx_t *pctx, struct msghdr *msg) {
    assert(pctx);
    assert(msg);

    #define IS_CMSG(c, lvl, type) (c->cmsg_level == (lvl) && c->cmsg_type == (type))
    #define CMSG_DATA_SIZE(c) ((c->cmsg_len > CMSG_LEN(0)) ? c->cmsg_len - CMSG_LEN(0) : 0)
    for (struct cmsghdr *c = CMSG_FIRSTHDR(msg); c; c = CMSG_NXTHDR(msg, c)) {
        const void   *data = CMSG_DATA(c);
        const size_t data_len = CMSG_DATA_SIZE(c);

        // We do not work with enough anciliary types to justify a switch case statement.
        // Careful: data_len must always be <= of the storage type.
        if (IS_CMSG(c, IPPROTO_IP, IP_RECVTTL) && data_len == sizeof(unsigned char))
            pctx->state.rtt.last_received = *(unsigned char *)data;
        else if (IS_CMSG(c, IPPROTO_IPV6, IPV6_HOPLIMIT) && data_len == sizeof(int))
            pctx->state.rtt.last_received = *(int *)data;
        else if (IS_CMSG(c, SOL_SOCKET, SO_TIMESTAMPNS) && data_len == sizeof(struct timespec))
            pctx->state.timers.last_received_probe_time = *(struct timespec *)data;
    }
    #undef IS_CMSG
    #undef CMSG_DATA_SIZE
}

void    parse_iphdr_anciliary_data(pingctx_t *pctx, const uint8_t *recvmsg_buffer) {
    assert(pctx && recvmsg_buffer);

    switch (pctx->config.socket->ai_family) {
        case AF_INET: {
                const struct iphdr *iphdr = (const struct iphdr *)recvmsg_buffer;
                pctx->state.rtt.last_received = iphdr->ttl;
            }
            break;
        case AF_INET6: {
                const struct ip6_hdr *iphdr = (const struct ip6_hdr *)recvmsg_buffer;
                pctx->state.rtt.last_received = iphdr->ip6_hlim;
            }
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }
}
