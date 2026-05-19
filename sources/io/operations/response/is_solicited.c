/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_solicited.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:11 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/18 20:30:43 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

// static bool is_solicited_ipv4_response(const struct response_s *self, const pingctx_t *pctx, const pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);

//     if (!self->state.is_well_formed)
//         return false;

//     const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;
//     uint16_t                ident;

//     if (self->ops.is_echo_reply(self)) {
//         ident = ntohs(icmp4hdr->un.echo.id);
//     } else {
//         const struct iphdr      *source_ip4hdr = (const struct iphdr *)self->map.icmp.payload;
//         const size_t            source_ip4hdr_size = (source_ip4hdr->ihl * 4);
//         const struct icmphdr    *source_icmp4hdr = (const struct icmphdr *)(self->map.icmp.payload + source_ip4hdr_size);
//         ident = ntohs(source_icmp4hdr->un.echo.id);
//     }

//     if (pctx->config.params.ident != ident)
//         return false;

//     return (icmp4hdr->type == ICMP_ECHOREPLY)
//         || (icmp4hdr->type == ICMP_TIME_EXCEEDED)
//         || (icmp4hdr->type == ICMP6_DST_UNREACH);
// }

bool    is_solicited_ipv4_response(const struct response_s *self, const pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    // const struct iphdr      *ip4hdr = (const struct iphdr *)self->map.ip.header;
    // const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;

    return true;
}

bool    is_solicited_ipv6_response(const struct response_s *self, const pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    // const struct ip6_hdr    *ip6hdr = (const struct ip6_hdr *)self->map.ip.header;
    // const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;

    return true;
}