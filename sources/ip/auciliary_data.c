/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   auciliary_data.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:55:48 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/06 10:37:16 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping_ip.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    parse_msghdr_anciliary_data(pingctx_t *pctx, icmpresp_t *icmpresp) {
    assert(pctx && (pctx->io.msg.msg_iov && pctx->io.msg.msg_iovlen == 1));
    assert(icmpresp && (icmpresp->body) && (icmpresp->length >= ICMP_MIN_MESSAGE_SIZE && icmpresp->length < ICMP_MAX_MESSAGE_SIZE));

    struct msghdr *msg = &pctx->io.msg;

    #define IS_CMSG(c, lvl, type) (c->cmsg_level == (lvl) && c->cmsg_type == (type))
    #define CMSG_DATA_SIZE(c) ((c->cmsg_len > CMSG_LEN(0)) ? c->cmsg_len - CMSG_LEN(0) : 0)
    for (struct cmsghdr *c = CMSG_FIRSTHDR(msg); c; c = CMSG_NXTHDR(msg, c)) {
        const void   *data = CMSG_DATA(c);
        const size_t data_len = CMSG_DATA_SIZE(c);

        // We do not work with enough anciliary types to justify a switch case statement.
        // Careful: data_len must always be <= of the storage type.
        if (IS_CMSG(c, IPPROTO_IP, IP_RECVTTL) && data_len == sizeof(unsigned char))
            icmpresp->netinfo.hop_limit = *(unsigned char *)data;
        else if (IS_CMSG(c, IPPROTO_IPV6, IPV6_HOPLIMIT) && data_len == sizeof(int))
            icmpresp->netinfo.hop_limit = *(int *)data;
        else if (IS_CMSG(c, SOL_SOCKET, SO_TIMESTAMPNS) && data_len == sizeof(struct timespec))
            icmpresp->timers.rcvd_time = *(struct timespec *)data;
    }
    #undef IS_CMSG
    #undef CMSG_DATA_SIZE
}

void    parse_iphdr_anciliary_data(const pingctx_t *pctx, const iphdr_t *iphdr, icmpresp_t *icmpresp) {
    assert(pctx);
    assert(iphdr && (iphdr->header) && (iphdr->header_len == IP4_HEADER_SIZE || iphdr->header_len == IP6_HEADER_SIZE));

    const int   ai_family = pctx->config.socket->ai_family;

    if (!iphdr->header || iphdr->header_len == 0)
        return;

    switch (ai_family) {
        case AF_INET:
            icmpresp->netinfo.hop_limit = iphdr->header->v4.ttl;
            break;
        case AF_INET6:
            icmpresp->netinfo.hop_limit = iphdr->header->v6.ip6_hlim;
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }
}
