/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_address.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/24 14:00:54 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/**
 * Things to know about getaddrinfo() and how it relates to ping:
 * 
 * 1. Ping doesn't target services (as no port is provided).
 *    This implies the `service` argument of getaddrinfo() should always be NULL.
 * 2. When no `service` is provided, getaddrinfo() doesn't verify the capabilities
 *    of target remote host. It hydrates it's return values based on local capabilities.
 *    Thus, any returned address can represent any transport protocol (TCP, UDP, ICMP, RAW...).
 * 3. getaddrinfo() might return multiple entries for the same IP address. These do
 *    not represent the remote host's capabilities but rather hydrate the result based
 *    on local socket types.
*/

/* * =============================== STATIC =============================== * */

/* Sticking to constants but we could use `get_protocol()` if we want more portable code. */
// static int  get_protocol(const char *protocol_name, const int fallback) {
//     struct protoent *protocol_entry = getprotobyname(protocol_name);
//     return protocol_entry ? protocol_entry->p_proto : fallback;
// }

static int  pick_icmp_ai_family(const options_t *options) {
    // The ICMP protocol is part of the core IPv4 and IPv6 protocol implementations.
    // We will only consider 'AF_INET | AF_INET6' ai_families.
    // At this time, AF_UNSPEC only returns AF_INET and AF_INET6 addresses due to DNS standards.
    // TODO: for future proofing we might want to filter the results. I'm not gonna bother.
    static const int    options_to_ai_family[4] = {
        [0b00] = AF_UNSPEC,
        [0b01] = AF_INET,
        [0b10] = AF_INET6,
        [0b11] = AF_UNSPEC,
    };
    unsigned idx =
        ((options->rtf_ipv4 == true) << 0)|
        ((options->rtf_ipv6 == true) << 1);
    return options_to_ai_family[idx];
}

static int  pick_icmp_ai_socktype(const options_t *options) {
    assert(options);
    // ping use SOCK_DGRAM (unprivileged ICMP socket) or SOCK_RAW.
    // As SOCK_DGRAM is a fundamental socket type in any compliant TCP/IP stack.
    // It is more reliable for scanning than SOCK_RAW which might be excluded in some cases.
    return SOCK_DGRAM;
}

static int  pick_icmp_ai_protocol(const options_t *options) {
    assert(options);
    // We already deduplicated IP addresses through ai_socktype.
    // And we do not care agout the transport service and layer of the OSI model.
    // Thus we can leave the protocol unspecified.
    return 0;
}

static int  pick_icmp_ai_flags(const options_t *options) {
    assert(options);
    // AI_PASSIVE: ignored as we do not need to set a fixed IP nor PORT.
    // AI_CANONNAME: We might want to retrieve the canonical name for logging.
    // AI_NUMERICHOST: Not while sending. Only on reception.
    // AI_V4MAPPED: we do not desired to use IPv4 mapped addresses.
    // AI_ALL: we do not desired to use IPv4 mapped addresses.
    // AI_ADDR: interesting but the loopback address is excluded.
    //                For this to be usable, should add a dedicated filter based on options->host_operand.
    // AI_IDN: we do not care about languages in this implementation.
    // AI_CANONIDN: we do not care about languages in this implementation.
    // AI_NUMERICSERV: ignored as we do not ping PORTs.
    return AI_CANONNAME;
}

/* * ============================== EXTERNAL ============================== * */

struct addrinfo build_icmp_addrinfo_hints(const options_t *options) {
    assert(options);
    return (struct addrinfo) {
        .ai_family = pick_icmp_ai_family(options),
        .ai_socktype = pick_icmp_ai_socktype(options),
        .ai_protocol = pick_icmp_ai_protocol(options),
        .ai_flags = pick_icmp_ai_flags(options),
    };
}

bool    is_address_routable(const netaddr_t *dest) {
    assert(dest && dest->sockaddr_len > 0);

    int probe_fd = socket(dest->sockaddr.ss_family, SOCK_DGRAM, 0);
    if (probe_fd < 0)
        return false;

    if (connect(probe_fd, (const struct sockaddr *)&dest->sockaddr, dest->sockaddr_len) < 0)
        if (errno == ENETUNREACH || errno == EHOSTUNREACH)
            return close(probe_fd), false;
    return close(probe_fd), true;
}
