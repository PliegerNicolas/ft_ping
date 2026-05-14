/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 16:15:03 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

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

struct addrinfo build_icmp_addrinfo_hints(const options_t *restrict options) {
    assert(options);
    return (struct addrinfo) {
        .ai_family = pick_icmp_ai_family(options),
        // ping use SOCK_DGRAM (unprivileged ICMP socket) or SOCK_RAW.
        // As SOCK_DGRAM is a fundamental socket type in any compliant TCP/IP stack.
        // It is more reliable than SOCK_RAW which might be excluded in some optionss.
        .ai_socktype = SOCK_DGRAM,
        // We already deduplicated IP addresses through ai_socktype.
        // And we do not care agout the transport service and layer of the OSI model.
        // Thus we can leave the protocol unspecified.
        .ai_protocol = 0,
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
        .ai_flags = AI_CANONNAME,
    };
}

static bool is_address_routable() {
    return true;
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping(const options_t *options) {
    assert(options);

    struct addrinfo hints = {0};
    struct addrinfo *ai_list = NULL;
    struct addrinfo *current_ai = NULL;
    int             gai_res = 0;
    sock_t          sock = {0};

    if (!options->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand");

    hints = build_icmp_addrinfo_hints(options);
    gai_res = getaddrinfo(options->host_operand, NULL, &hints, &ai_list);

    if (gai_res != 0) {
        freeaddrinfo(ai_list);
        if (DEBUG)
            ping_error(EC_ERROR, 0, "%s: %s", options->host_operand, gai_strerror(gai_res));
        else
            ping_error(EC_ERROR, 0, "unknown host");
    }

    current_ai = ai_list;
    while (current_ai) {
        sock = build_icmp_socket(current_ai->ai_family);

        if (sock.fd < 0) {
            current_ai = current_ai->ai_next;
            continue;
        }

        if (!set_icmp_socket_options(options, &sock)) {
            freeaddrinfo(ai_list);
            close(sock.fd);
            ping_error(EC_ERROR, errno, "setsockopt failed");
        }

        if (is_address_routable(current_ai->ai_addr, current_ai->ai_addrlen))
            break;

        close(sock.fd);
        current_ai = current_ai->ai_next;
    }

    netaddr_t netaddr = {0};
    memcpy(&netaddr.sockaddr, current_ai->ai_addr, current_ai->ai_addrlen);
    netaddr.sockaddr_len = current_ai->ai_addrlen;

    freeaddrinfo(ai_list);

    pingctx_t  pctx = build_ping_context(options, &sock, &netaddr);

    struct pollfd   pollset = {
        .fd = sock.fd,
        .events = POLLIN,
        .revents = 0,
    };
    struct iovec    iovec = {
        .iov_base = pctx.io.recvbuf,
        .iov_len = sizeof(pctx.io.recvbuf),
    };
    struct msghdr   msghdr = {
        .msg_name = (struct sockaddr*)&netaddr.sockaddr,
        .msg_namelen = netaddr.sockaddr_len,
        .msg_iov = &iovec,
        .msg_iovlen = 1,
        .msg_control = pctx.io.ctrlbuf,
        .msg_controllen = sizeof(pctx.io.ctrlbuf),
    };

    pctx.io.pollset = &pollset;
    pctx.io.iovec = &iovec;
    pctx.io.msghdr = &msghdr;

    const exit_codes_t  ecode = ping_host(&pctx);

    close(sock.fd);
    return ecode;
}

// first ping x2 average rtt that's weard => due to kernel overhead on retrieval. My current solution ius ok but would be more precise to use embedded timestamp from the pkg.
// some ctrl+c fks it up.