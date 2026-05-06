/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   header.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:56:28 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/06 11:09:05 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

size_t  get_icmphdr_size(const int ai_family) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);

    switch (ai_family) {
        case AF_INET:
            return ICMP4_HEADER_SIZE;
        case AF_INET6:
            return ICMP6_HEADER_SIZE;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

uint16_t    extract_seqnum_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    assert(icmpresp && icmpresp->overlay.header && icmpresp->overlay.header_len == get_icmphdr_size(pctx->config.socket->ai_family));

    const int   ai_family = pctx->config.socket->ai_family;

    switch (ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return ntohs(icmp4hdr->un.echo.sequence);
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return ntohs(icmp6hdr->icmp6_seq);
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}
