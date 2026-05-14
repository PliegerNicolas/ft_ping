/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   header.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:56:28 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 17:18:04 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping_ip.h"

/* * =============================== STATIC =============================== * */

static inline bool  has_valid_ip6hdr_version(const struct ip6_hdr *ip6hdr) {
    assert(ip6hdr);
    return (ip6hdr->ip6_vfc >> 4) == 6;
}

/** @note [RFC8200#section-4](https://datatracker.ietf.org/doc/html/rfc8200#section-4) */
static size_t   get_ip6_extension_headers_len(const struct ip6_hdr *ip6hdr, const uint8_t *buffer, const size_t buffer_len) {
    assert(ip6hdr && buffer && (void *)ip6hdr == (void *)buffer);
    assert(has_valid_ip6hdr_version(ip6hdr));

    # define MIN_EXTHDR_SIZE (8)

    uint8_t     exthdr_type = ip6hdr->ip6_nxt;
    size_t      offset = sizeof(*ip6hdr);

    while (offset + MIN_EXTHDR_SIZE <= buffer_len) {
        const struct ip6_ext    *exthdr = (const struct ip6_ext *)(buffer + offset);
        size_t                  exthdr_len = 0;

        switch (exthdr_type) {
            case IPPROTO_HOPOPTS:
            case IPPROTO_ROUTING:
            case IPPROTO_DSTOPTS:
                exthdr_len = (exthdr->ip6e_len + 1) * 8;
                break;
            case IPPROTO_FRAGMENT:
                exthdr_len = sizeof(struct ip6_frag);
                break;
            case IPPROTO_AH:
                exthdr_len = (exthdr->ip6e_len + 2) * 4;
                break;
            case IPPROTO_NONE:
                return offset;
            default:
                return offset;
        }

        if (exthdr_len == 0)
            return offset;

        exthdr_type = exthdr->ip6e_nxt;
        offset += exthdr_len;
    }

    return offset;
}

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
    assert(buffer && buffer_len < ICMP_MAX_PACKET_SIZE);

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

            if (has_valid_ip6hdr_version(&ip6hdr) == false)
                return invalid;

            ip6hdr_extended_size = get_ip6_extension_headers_len(&ip6hdr, buffer, buffer_len);
            if (ip6hdr_extended_size < ip6hdr_base_size || ip6hdr_extended_size > buffer_len)
                return invalid;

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
