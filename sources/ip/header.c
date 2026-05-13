/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   header.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:56:28 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/13 14:25:54 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping_ip.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

size_t  infer_min_iphdr_size(const int ai_family) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);

    switch (ai_family) {
        case AF_INET:
            return IP4_HEADER_SIZE;
        case AF_INET6:
            return IP6_HEADER_SIZE;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

iphdr_t build_iphdr(const pingctx_t *pctx, const uint8_t *buffer, const size_t buffer_len) {
    ASSERT_PCTX(pctx);
    assert(buffer && buffer_len < ICMP_MAX_MESSAGE_SIZE);

    const iphdr_t   invalid = {0};

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct iphdr    ip4hdr = {0};
            size_t          ip4hdr_base_size;
            size_t          ip4hdr_extended_size;

            if (buffer_len < sizeof(ip4hdr))
                return invalid;

            memcpy(&ip4hdr, buffer, sizeof(ip4hdr));
            ip4hdr_base_size = sizeof(ip4hdr);
            ip4hdr_extended_size = ip4hdr.ihl * sizeof(uint32_t);

            if (ip4hdr.version != 4 || ip4hdr_extended_size < ip4hdr_base_size || ip4hdr_extended_size > buffer_len)
                return invalid;

            if (compute_checksum(buffer, ip4hdr_extended_size) != 0)
                return invalid;

            return (iphdr_t){
                .header = { .v4 = ip4hdr },
                .header_len = ip4hdr_base_size,
                .options_len = ip4hdr_extended_size - ip4hdr_base_size,
            };
        case AF_INET6:
            struct ip6_hdr  ip6hdr = {0};
            size_t          ip6hdr_base_size;
            size_t          ip6hdr_extended_size;

            if (buffer_len < sizeof(ip6hdr))
                return invalid;

            memcpy(&ip6hdr, buffer, sizeof(ip6hdr));
            ip6hdr_base_size = sizeof(ip6hdr);
            ip6hdr_extended_size = ip6hdr_base_size; // We simplify. We should go up the extension headers chain but it's too much effort for now and should work in most cases.

            if ((ip6hdr.ip6_vfc >> 4) != 6)
                return invalid;

            // https://www.cisco.com/en/US/technologies/tk648/tk872/technologies_white_paper0900aecd8054d37d.html

            return (iphdr_t){
                .header = { .v6 = ip6hdr },
                .header_len = ip6hdr_base_size,
                .options_len = ip6hdr_extended_size - ip6hdr_base_size,
            };
        default:
            errno = EAFNOSUPPORT;
            return invalid;
    }
}
