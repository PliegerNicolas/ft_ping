/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   addrinfo.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 22:22:37 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/17 02:36:11 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

/* Sticking to constants but we could use `get_protocol()` if we want more portable code. */
// static int  get_protocol(const char *protocol_name, const int fallback) {
//     struct protoent *protocol_entry = getprotobyname(protocol_name);
//     return protocol_entry ? protocol_entry->p_proto : fallback;
// }

/* Pick */

static int  pick_ai_family(const uint32_t runtime_flags) {
    // The ICMP protocol is part of the core IPv4 and IPv6 protocol implementations.
    // Thus we only want to fetch IPv4 or IPv6 ai_families.

    // We cannot specify 'AF_INET | AF_INET6' with getaddrinfo().
    // We'll have to filter out undesired results ourselves (cf. is_addrinfo_icmp_capable()).
    static const int    config_to_ai_family[4] = {
        [0b00] = AF_UNSPEC,
        [0b01] = AF_INET,
        [0b10] = AF_INET6,
        [0b11] = AF_UNSPEC,
    };
    unsigned idx =
        (((runtime_flags & RUNTIME_FLAG_IPV4) != 0) << 0)|
        (((runtime_flags & RUNTIME_FLAG_IPV6) != 0) << 1);
    return config_to_ai_family[idx];
}

static inline int   pick_ai_socktype() {
    // We cannot specify 'SOCK_DGRAM | SOCK_RAW' with getaddrinfo().
    // We'll have to filter out undesired results ourselves (cf. is_addrinfo_icmp_capable()).

    // Would using SOCK_DGRAM only be a reasonable approach ?
    return 0;
}

static inline int   pick_ai_protocol() {
    // We cannot specify 'IPPROTO_IP | IPPROTO_UDP | IPPROTO_ICMP | IPPROTO_ICMPV6' with getaddrinfo().
    // We'll have to filter out undesired results ourselves (cf. is_addrinfo_icmp_capable()).

    // Would using IPPROTO_UDP only be a reasonable approach ?
    return 0;
}

static int  pick_ai_flags(const uint32_t runtime_flags) {
    // AI_PASSIVE: ignored as we do not need to set a fixed IP nor PORT.
    // AI_CANONNAME: We might want to retrieve the canonical name for logging.
    // AI_NUMERICHOST: cf. (runtime_flags & RUNTIME_FLAG_NUMERIC).
    // AI_V4MAPPED: we do not desired to use IPv4 mapped addresses.
    // AI_ALL: we do not desired to use IPv4 mapped addresses.
    // AI_ADDRCONFIG: interesting but the loopback address is excluded.
    //                For this to be usable, should add a dedicated filter based on config->host_operand.
    // AI_IDN: we do not care about languages in this implementation.
    // AI_CANONIDN: we do not care about languages in this implementation.
    // AI_NUMERICSERV: ignored as we do not ping PORTs.
    int ai_flags =
        (AI_CANONNAME)|
        (AI_NUMERICHOST & -((runtime_flags & RUNTIME_FLAG_NUMERIC) != 0));
    return ai_flags;
}

/* * ============================== EXTERNAL ============================== * */

/**
 * @brief Checks whether an addrinfo entry is ICMP-capable.
 * @note An ICMP-capable address satisfies:
 * 
 *  - `ai_family`: should match an IP protocol: `AF_INET[2], AF_INET6[10]`.
 * 
 *  - `ai_socktype`: Should match a connectionless socket type: `SOCK_DGRAM[2], SOCK_RAW[3]` relative to available `ai_families`.
 * 
 *  - `ai_protocol`: Should be ICMP compatible or unspecified: `IPPROTO_IP[0], IPPROTO_UDP[17], IPPROTO_ICMP[1], IPPROTO_ICMPV6[58]` relative to available `ai_families`.
 */
bool    is_addrinfo_icmp_capable(const int ai_family, const int ai_socktype, const int ai_protocol) {
    bool    family_ok =
        (ai_family == AF_INET) ||
        (ai_family == AF_INET6);
    bool    socktype_ok =
        (ai_socktype == SOCK_DGRAM) ||
        (ai_socktype == SOCK_RAW);
    bool    protocol_ok =
        (ai_protocol == IPPROTO_IP) ||
        (ai_protocol == IPPROTO_UDP) ||
        (ai_protocol == IPPROTO_ICMP && ai_family == AF_INET) ||
        (ai_protocol == IPPROTO_ICMPV6 && ai_family == AF_INET6);
    return family_ok && socktype_ok && protocol_ok;
}

/**
 * @brief Builds addrinfo hints for ICMP host resolution.
 * @note The returned `struct addrinfo hints` specifies the broadest conditions
 *       to match addresses suitable for ICMP sockets.
 *       These hints are used only for address lookup and do not necessarily
 *       match the parameters used to create the actual socket.
 */
struct addrinfo build_icmp_addrinfo_hints(const config_t *config) {
    assert(config);
    struct addrinfo hints = {0};

    hints.ai_family = pick_ai_family(config->runtime_flags);
    hints.ai_socktype = pick_ai_socktype();
    hints.ai_protocol = pick_ai_protocol();
    hints.ai_flags = pick_ai_flags(config->runtime_flags);

    return hints;
}
