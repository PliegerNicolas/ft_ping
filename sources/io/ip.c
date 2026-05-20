/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ip.c                                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 17:40:35 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/20 11:58:32 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/** @note [RFC8200#Section-4.1](https://datatracker.ietf.org/doc/html/rfc8200#section-4.1) */
# define MAX_IPV6_EXT_HDRS (8)

struct ipv6_exthdrs {
    size_t total_length;
    uint8_t protocol;
    bool malformed;
};

struct ip6_hdr_info {
    uint8_t nxt_hdr;
    size_t  size;
};

/* * =============================== STATIC =============================== * */

/** @note [RFC8200#Section-4](https://datatracker.ietf.org/doc/html/rfc8200#section-4) */
static inline bool  is_expected_ipV6_extension_header(const uint8_t protocol_id) {
    if (protocol_id == IPPROTO_ESP || protocol_id == IPPROTO_NONE) // Can't parse ESP header. It is an encryption boundary. The data after it is encrypted thus any nxt_hdr cannot be parsed.
        return false;
    return protocol_id == IPPROTO_HOPOPTS 
        || protocol_id == IPPROTO_ROUTING 
        || protocol_id == IPPROTO_DSTOPTS 
        || protocol_id == IPPROTO_FRAGMENT 
        || protocol_id == IPPROTO_AH;
}

static struct ip6_hdr_info  parse_ipV6_exthdr(const uint8_t protocol_id, const uint8_t *exthdr_cursor, const size_t buffer_length) {
    assert(exthdr_cursor);

    # define MIN_IPPROTO_HOPOPTS_HDR_SIZE (8) // @note [RFC8200#Section-4.3](https://datatracker.ietf.org/doc/html/rfc8200#section-4.3)
    # define MIN_IPPROTO_ROUTING_HDR_SIZE (8) // @note [RFC8200#Section-4.4](https://datatracker.ietf.org/doc/html/rfc8200#section-4.4)
    # define MIN_IPPROTO_DSTOPTS_HDR_SIZE (8) // @note [RFC8200#Section-4.6](https://datatracker.ietf.org/doc/html/rfc8200#section-4.6)
    # define MIN_IPPROTO_FRAGMENT_HDR_SIZE (8) // @note [RFC8200#Section-4.5](https://datatracker.ietf.org/doc/html/rfc8200#section-4.5)
    # define MIN_IPPROTO_AH_HDR_SIZE (12) // @note [RFC4302#Section-2.2](https://datatracker.ietf.org/doc/html/rfc4302#section-2.2)

    switch (protocol_id) {
        case IPPROTO_HOPOPTS: {
            if (buffer_length < sizeof(struct ip6_hbh))
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            struct ip6_hbh  opt_hdr = {0};
            memcpy(&opt_hdr, exthdr_cursor, sizeof(opt_hdr));
            const size_t    opt_hdr_size = ((size_t)opt_hdr.ip6h_len + 1) * 8;
            if (opt_hdr_size < MIN_IPPROTO_HOPOPTS_HDR_SIZE || opt_hdr_size > buffer_length)
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            return (struct ip6_hdr_info) { .nxt_hdr = opt_hdr.ip6h_nxt, .size = opt_hdr_size };
        }
        case IPPROTO_ROUTING: {
            if (buffer_length < sizeof(struct ip6_rthdr))
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            struct ip6_rthdr    opt_hdr = {0};
            memcpy(&opt_hdr, exthdr_cursor, sizeof(opt_hdr));
            const size_t    opt_hdr_size = ((size_t)opt_hdr.ip6r_len + 1) * 8;
            if (opt_hdr_size < MIN_IPPROTO_ROUTING_HDR_SIZE || opt_hdr_size > buffer_length)
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            return (struct ip6_hdr_info) { .nxt_hdr = opt_hdr.ip6r_nxt, .size = opt_hdr_size };
        }
        case IPPROTO_DSTOPTS: {
            if (buffer_length < sizeof(struct ip6_dest))
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            struct ip6_dest opt_hdr = {0};
            memcpy(&opt_hdr, exthdr_cursor, sizeof(opt_hdr));
            const size_t    opt_hdr_size = ((size_t)opt_hdr.ip6d_len + 1) * 8;
            if (opt_hdr_size < MIN_IPPROTO_DSTOPTS_HDR_SIZE || opt_hdr_size > buffer_length)
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            return (struct ip6_hdr_info) { .nxt_hdr = opt_hdr.ip6d_nxt, .size = opt_hdr_size };
        }
        case IPPROTO_FRAGMENT: {
            if (buffer_length < sizeof(struct ip6_frag))
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            struct ip6_frag opt_hdr = {0};
            memcpy(&opt_hdr, exthdr_cursor, sizeof(opt_hdr));
            const size_t    opt_hdr_size = sizeof(struct ip6_frag);
            return (struct ip6_hdr_info) { .nxt_hdr = opt_hdr.ip6f_nxt, .size = opt_hdr_size };
        }
        case IPPROTO_AH: {
            // No practical struct provided so we'll just parse it raw.
            if (buffer_length < 8)
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            const uint8_t   nxthdr = exthdr_cursor[0];
            const uint8_t   hdrlen = exthdr_cursor[1];
            const size_t    opt_hdr_size = ((size_t)hdrlen + 2) * 4;
            if (opt_hdr_size < MIN_IPPROTO_AH_HDR_SIZE || opt_hdr_size > buffer_length)
                return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
            return (struct ip6_hdr_info) { .nxt_hdr = nxthdr, .size = opt_hdr_size };
        }
        default: {
            errno = EPROTO;
            assert(0 && "Unexpected protocol ID while parsing IPv6 extension headers.");
            return (struct ip6_hdr_info) { .nxt_hdr = IPPROTO_NONE, .size = 0 };
        }
    }
}

/**
 * @param buffer Must point to the first IPv6 extension header. In other words at the end of the IPv6 header.
 * @param initial_protocol_id The initial `(struct ip6_hdr).ip6_nxt` value.
 * @note [RFC8200#Section-4](https://datatracker.ietf.org/doc/html/rfc8200#section-4) & [ipv6 extension headers](https://www.iana.org/assignments/ipv6-parameters/ipv6-parameters.xhtml)
*/
static struct ipv6_exthdrs  parse_ipV6_ext_hdrs(const uint8_t *buffer, const size_t buffer_len, const uint8_t initial_protocol_id) {
    assert(buffer);

    size_t          total_exthdrs_len = 0;

    uint8_t         curr_protocol_id = initial_protocol_id;
    size_t          exthdrs_count = 0;

    # define MIN_EXTHDR_SIZE (sizeof(struct ip6_ext))

    if (is_expected_ipV6_extension_header(initial_protocol_id) && buffer_len < MIN_EXTHDR_SIZE)
        return (struct ipv6_exthdrs) { .malformed = true };

    while (is_expected_ipV6_extension_header(curr_protocol_id)) {
        if (exthdrs_count >= MAX_IPV6_EXT_HDRS)
            return (struct ipv6_exthdrs) { .malformed = true };

        if (MIN_EXTHDR_SIZE > buffer_len - total_exthdrs_len)
            return (struct ipv6_exthdrs) { .malformed = true };

        const uint8_t               *curr_exthdr_cursor = buffer + total_exthdrs_len;
        const size_t                remaining_buffer_len = buffer_len - total_exthdrs_len;
        const struct ip6_hdr_info   curr_exthdr_info = parse_ipV6_exthdr(curr_protocol_id, curr_exthdr_cursor, remaining_buffer_len);

        // We do not support jumbo frames.
        if (curr_exthdr_info.size == 0 || curr_exthdr_info.size > buffer_len - total_exthdrs_len)
            return (struct ipv6_exthdrs) { .malformed = true };

        curr_protocol_id = curr_exthdr_info.nxt_hdr;
        total_exthdrs_len += curr_exthdr_info.size;
        exthdrs_count++;
    }

    return (struct ipv6_exthdrs) {
        .total_length = total_exthdrs_len,
        .protocol = curr_protocol_id,
        .malformed = false
    };
}

/* * ============================== EXTERNAL ============================== * */

/** @param buffer Must point to the beginning of an IPv4 header */
bool    is_well_formed_ipV4_hdr(const uint8_t *ip_packet, const size_t ip_packet_len) {
    assert(ip_packet);

    struct iphdr    ip4hdr = {0};

    if (ip_packet_len < sizeof(ip4hdr))
        return false;

    memcpy(&ip4hdr, ip_packet, sizeof(ip4hdr));

    const uint8_t   version = ip4hdr.version;
    if (version != 4)
        return false;

    const size_t    ip4hdr_extended_size = ip4hdr.ihl * 4;
    if (ip4hdr_extended_size < sizeof(ip4hdr) || ip4hdr_extended_size > ip_packet_len)
        return false;

    if (compute_checksum(ip_packet, ip4hdr_extended_size) != 0)
        return false;

    return true;
}

/** @param buffer Must point to the beginning of an IPv6 header */
bool    is_well_formed_ipV6_hdr(const uint8_t *ip_packet, const size_t ip_packet_len) {
    assert(ip_packet);

    struct ip6_hdr  ip6hdr = {0};

    if (ip_packet_len < sizeof(ip6hdr))
        return false;

    memcpy(&ip6hdr, ip_packet, sizeof(ip6hdr));

    const uint8_t   version = ip6hdr.ip6_vfc >> 4;
    if (version != 6)
        return false;

    const size_t    ip6hdr_base_size = sizeof(ip6hdr);
    const size_t    ip6_payload_size = ntohs(ip6hdr.ip6_plen);

    if (ip6_payload_size == 0 || (ip6_payload_size > (ip_packet_len - ip6hdr_base_size)))
        return false;

    const uint8_t   *extension_headers_cursor = ip_packet + ip6hdr_base_size;
    const struct ipv6_exthdrs exthdrs = parse_ipV6_ext_hdrs(extension_headers_cursor, ip6_payload_size, ip6hdr.ip6_nxt);
    
    if (exthdrs.malformed || exthdrs.total_length > ip6_payload_size)
        return false;

    const size_t    ip6hdr_extended_size = ip6hdr_base_size + exthdrs.total_length;
    if (ip6hdr_extended_size < ip6hdr_base_size || ip6hdr_extended_size > ip_packet_len)
        return false;

    /**
     * The calculation of the IPv6 checksum is delegated to layer 4.
     * In our case when handling the ICMP6 header/message.
    */

    return true;
}






/** @param buffer Must point to the beginning of an IPv4 header and be well formed */
ipXhdr_t    parse_ipV4_hdr(const uint8_t *ip_packet, const size_t ip_packet_len) {
    assert(ip_packet);
    assert(ip_packet_len >= sizeof(struct iphdr));

    if (ip_packet_len < sizeof(struct iphdr))
        return (ipXhdr_t){ .version = V4, .protocol = IPPROTO_NONE };

    struct iphdr    ip4hdr = {0};
    memcpy(&ip4hdr, ip_packet, sizeof(ip4hdr));

    if (ip4hdr.ihl * 4 < sizeof(struct iphdr))
        return (ipXhdr_t){ .version = V4, .protocol = IPPROTO_NONE };

    const size_t    ip4hdr_size = sizeof(ip4hdr);
    const size_t    ip4hdr_options_size = (size_t)(ip4hdr.ihl * 4) - ip4hdr_size;

    return (ipXhdr_t) {
        .version = V4,
        .protocol = ip4hdr.protocol,
        .header_length = ip4hdr_size,
        .options_length = ip4hdr_options_size,
        .hop_limit = ip4hdr.ttl,
        // TODO: here
        // .src = NULL,
        // .dest = NULL,
    };
}

/** @param buffer Must point to the beginning of an IPv6 header and be well formed */
ipXhdr_t    parse_ipV6_hdr(const uint8_t *ip_packet, const size_t ip_packet_len) {
    assert(ip_packet);
    assert(ip_packet_len >= sizeof(struct ip6_hdr));

    if (ip_packet_len < sizeof(struct ip6_hdr))
        return (ipXhdr_t){ .version = V6, .protocol = IPPROTO_NONE };

    struct ip6_hdr  ip6hdr = {0};
    memcpy(&ip6hdr, ip_packet, sizeof(ip6hdr));

    const size_t    ip6hdr_size = sizeof(ip6hdr);
    const size_t    ip6hdr_payload_size = MIN(ntohs(ip6hdr.ip6_plen), ip_packet_len);

    if (ip6hdr_payload_size == 0 || (ip6hdr_payload_size > (ip_packet_len - ip6hdr_size)))
        return (ipXhdr_t){ .version = V6, .protocol = IPPROTO_NONE };

    const uint8_t               *extension_headers_cursor = ip_packet + ip6hdr_size;
    const struct ipv6_exthdrs   exthdrs = parse_ipV6_ext_hdrs(extension_headers_cursor, ip6hdr_payload_size, ip6hdr.ip6_nxt);

    if (exthdrs.malformed)
        return (ipXhdr_t){ .version = V6, .protocol = IPPROTO_NONE };

    return (ipXhdr_t) {
        .version = V6,
        .protocol = exthdrs.protocol,
        .header_length = ip6hdr_size,
        .options_length = exthdrs.total_length,
        .hop_limit = ip6hdr.ip6_hlim,
        // TODO: here
        // .src = NULL,
        // .dest = NULL,
    };
}
