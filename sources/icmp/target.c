/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   target.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 00:23:38 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 02:17:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

static bool is_icmp_capable(const struct addrinfo *ai) {
    assert(ai);

    bool    family_ok =
        (ai->ai_family == AF_INET) ||
        (ai->ai_family == AF_INET6);
    bool sock_ok =
        (ai->ai_socktype == SOCK_RAW) ||
        (ai->ai_socktype == SOCK_DGRAM);
    bool proto_ok =
        (ai->ai_family == AF_INET && (ai->ai_protocol == 0 || ai->ai_protocol == IPPROTO_ICMP)) ||
        (ai->ai_family == AF_INET6 && (ai->ai_protocol == 0 || ai->ai_protocol == IPPROTO_ICMPV6));

    return family_ok && sock_ok && proto_ok;
}

static icmp_proto_t  match_icmp_protocol(const struct addrinfo *ai) {
    assert(ai);
    static const icmp_proto_t   ai_flags_to_icmp_proto[3] = {
        [0b00] = ICMP_PROTO_UNKNOWN,
        [0b01] = ICMP_PROTO_V4,
        [0b10] = ICMP_PROTO_V6,
    };
    const bool  icmp_capable = is_icmp_capable(ai);
    const unsigned idx = 0 |
        (icmp_capable && ai->ai_family == AF_INET) << 0 |
        (icmp_capable && ai->ai_family == AF_INET6) << 1;
    return ai_flags_to_icmp_proto[idx];
}

/* AI_FLAGS */

/**
 * @param runtime_flags Refers to `config.runtime_flags`.
 * @return AF_UNSPEC || AF_INET || AF_INET6
*/
static int  pick_ai_family(const uint32_t runtime_flags) {
    static const int    rtflags_to_ai_family[4] = {
        [0b00] = AF_UNSPEC,
        [0b01] = AF_INET,
        [0b10] = AF_INET6,
        [0b11] = AF_UNSPEC,
    };
    const unsigned idx = 0 |
        ((runtime_flags & RUNTIME_FLAG_IPV4) != 0) << 0 |
        ((runtime_flags & RUNTIME_FLAG_IPV6) != 0) << 1;
    return rtflags_to_ai_family[idx];
}

/**
 * @param runtime_flags Refers to `config.runtime_flags`.
 * @return AI_ADDRCONFIG || AI_ADDRCONFIG | AI_NUMERICHOST
*/
static int  pick_ai_flags(const uint32_t runtime_flags) {
    static const int    rtflags_to_ai_flags[4] = {
        [0b0] = 0,
        [0b1] = AI_NUMERICHOST,
    };
    const unsigned idx = 0 |
        ((runtime_flags & RUNTIME_FLAG_NUMERIC) != 0) << 0;
    return AI_ADDRCONFIG | rtflags_to_ai_flags[idx];
}

static int  pick_ipproto(const icmp_proto_t icmpproto) {
    static const int    icmpproto_to_ipproto[3] = {
        [0b00] = IPPROTO_ICMP,
        [0b01] = IPPROTO_ICMP,
        [0b10] = IPPROTO_ICMPV6,
    };
    const unsigned idx = 0 |
        (icmpproto == ICMP_PROTO_V4) << 0 |
        (icmpproto == ICMP_PROTO_V6) << 1;
    return icmpproto_to_ipproto[idx];
}

/* * ============================== EXTERNAL ============================== * */

target_t    resolve_icmp_target(const config_t *config) {
    assert(config && config->host_operand);
    
    target_t        target = { .socket.fd = -1 };
    struct addrinfo *addrinfos = NULL;
    struct addrinfo hints = {0};

    hints.ai_family = pick_ai_family(config->runtime_flags);
    hints.ai_socktype = 0;
    hints.ai_protocol = 0;
    hints.ai_flags = pick_ai_flags(config->runtime_flags);

    if (getaddrinfo(config->host_operand, NULL, &hints, &addrinfos) != 0)
        return target;

    for (struct addrinfo *ai = addrinfos; ai != NULL; ai = ai->ai_next) {
        const icmp_proto_t  icmp_proto = match_icmp_protocol(ai);
        if (icmp_proto == ICMP_PROTO_UNKNOWN)
            continue;

        target.icmp_protocol = icmp_proto;
        target.socket.family = ai->ai_family;
        target.socket.socktype = ai->ai_socktype;
        target.socket.protocol = pick_ipproto(icmp_proto);

        int sockfd = socket(target.socket.family, target.socket.socktype, target.socket.protocol);
        if (sockfd < 0) {
            target.err_code = errno;
            continue;
        }

        // ip ttl
        // ip timestamp
        // receive timout
        // send buffer size
        // 
        // set setsockopt() ?

        target.socket.fd = sockfd;
        target.addrinfo.addrlen = ai->ai_addrlen;
        memcpy(&target.addrinfo.addr, ai->ai_addr, ai->ai_addrlen);
        break;
    }

    freeaddrinfo(addrinfos);
    return target;
}
