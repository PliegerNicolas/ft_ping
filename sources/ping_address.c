/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_address.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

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

static int  pick_icmp_ai_family(const struct config_s *cfg) {
    // The ICMP protocol is part of the core IPv4 and IPv6 protocol implementations.
    // We will only consider 'AF_INET | AF_INET6' ai_families.
    // At this time, AF_UNSPEC only returns AF_INET and AF_INET6 addresses due to DNS standards.
    // @todo: for future proofing we might want to filter the results. I'm not gonna bother.
    static const int    rtf_to_ai_family[4] = {
        [0b00] = AF_UNSPEC,
        [0b01] = AF_INET,
        [0b10] = AF_INET6,
        [0b11] = AF_UNSPEC,
    };
    unsigned idx =
        ((cfg->rtf_ipv4 == true) << 0)|
        ((cfg->rtf_ipv6 == true) << 1);
    return rtf_to_ai_family[idx];
}

static int  pick_icmp_ai_socktype() {
    // ping use SOCK_DGRAM (unprivileged ICMP socket) or SOCK_RAW.
    // As SOCK_DGRAM is a fundamental socket type in any compliant TCP/IP stack.
    // It is more reliable for scanning than SOCK_RAW which might be excluded in some cases.
    return SOCK_DGRAM;
}

static int  pick_icmp_ai_protocol() {
    // We already deduplicated IP addresses through ai_socktype.
    // And we do not care agout the transport service and layer of the OSI model.
    // Thus we can leave the protocol unspecified.
    return 0;
}

static int  pick_icmp_ai_flags() {
    // AI_PASSIVE: ignored as we do not need to set a fixed IP nor PORT.
    // AI_CANONNAME: We might want to retrieve the canonical name for logging.
    // AI_NUMERICHOST: Not while sending. Only on reception.
    // AI_V4MAPPED: we do not desired to use IPv4 mapped addresses.
    // AI_ALL: we do not desired to use IPv4 mapped addresses.
    // AI_ADDR: interesting but the loopback address is excluded.
    //                For this to be usable, should add a dedicated filter based on cfg->host_operand.
    // AI_IDN: we do not care about languages in this implementation.
    // AI_CANONIDN: we do not care about languages in this implementation.
    // AI_NUMERICSERV: ignored as we do not ping PORTs.
    return AI_CANONNAME;
}

/* * ============================== EXTERNAL ============================== * */

struct addrinfo build_icmp_addrinfo_hints(const struct config_s *cfg) {
    assert(cfg);
    return (struct addrinfo) {
        .ai_family = pick_icmp_ai_family(cfg),
        .ai_socktype = pick_icmp_ai_socktype(),
        .ai_protocol = pick_icmp_ai_protocol(),
        .ai_flags = pick_icmp_ai_flags(),
    };
}

/**
 * @return 0, or the `connect()` error that makes `dest` unusable:
 * `ENETUNREACH`/`EHOSTUNREACH`, or `EACCES` for a broadcast address (no `SO_BROADCAST`).
*/
int probe_route(const netaddr_t *dest) {
    assert(dest && dest->sockaddr_len > 0);

    const int   probe_fd = socket(dest->sockaddr.ss_family, SOCK_DGRAM, 0);
    if (probe_fd < 0)
        return 0; // Can't probe: let the ICMP socket report the problem.

    int route_errno = 0;
    if (connect(probe_fd, (const struct sockaddr *)&dest->sockaddr, dest->sockaddr_len) < 0
        && (errno == ENETUNREACH || errno == EHOSTUNREACH || errno == EACCES))
        route_errno = errno;
    close(probe_fd);
    return route_errno;
}
