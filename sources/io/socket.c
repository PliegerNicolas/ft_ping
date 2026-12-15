/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/30 21:58:54 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

static int  resolve_ai_family(const int ai_family) {
    switch(ai_family) {
        case AF_INET:
            return AF_INET;
        case AF_INET6:
            return AF_INET6;
        default:
            return AF_INET;
    }
}

static int resolve_ai_protocol(const int ai_family) {
    switch(ai_family) {
        case AF_INET6:
            return IPPROTO_ICMPV6;
        case AF_INET:
            return IPPROTO_ICMP;
        default:
            return IPPROTO_ICMP;
    }
}

// htons(ETH_P_ALL)

/* * ============================== EXTERNAL ============================== * */

bool    set_icmp_socket_options(const struct config_s *cfg, const sock_t *sock) {
    assert(sock);
    assert(sock->fd >= 0);

    // Set receive timeout. It waits max 1 sec for an answer on recv_* functions. Just in case.
    struct timeval  tv = { .tv_sec = 1, .tv_usec = 0 };
    if (setsockopt(sock->fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
        return false;

    // Set send timeout, to prevent blocking forever on sends.
    if (setsockopt(sock->fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) < 0)
        return false;

    // Enable debugging if option set (`config_s.rtf_debug`).
    if (cfg->rtf_debug && setsockopt(sock->fd, SOL_SOCKET, SO_DEBUG, &(int){1}, sizeof(int)) < 0)
        return false;

    // Bypass routing table if option set.
    if (cfg->rtf_ignore_routing && setsockopt(sock->fd, SOL_SOCKET, SO_DONTROUTE, &(int){1}, sizeof(int)) < 0)
        return false;

    // Enable receiving packet timestamp via ancillary data (SO_TIMESTAMPNS for CLOCK_REALTIME struct timespec).
    if (setsockopt(sock->fd, SOL_SOCKET, SO_TIMESTAMPNS, &(int){1}, sizeof(int)) < 0)
        return false;

    // Set IP specific socket options.
    switch (sock->ai_family) {
        case AF_INET:
            // Raw sockets receive ICMP errors as packets: the error queue is for DGRAM only.
            if (sock->ai_socktype == SOCK_DGRAM && setsockopt(sock->fd, IPPROTO_IP, IP_RECVERR, &(int){1}, sizeof(int)) < 0)
                return false;
            // Set hop limit (TTL) if option set.
            if (cfg->time_to_live > 0 && setsockopt(sock->fd, IPPROTO_IP, IP_TTL, &cfg->time_to_live, sizeof(cfg->time_to_live)) < 0)
                return false;
            // Set type of service if option set.
            if (cfg->type_of_service > 0 && setsockopt(sock->fd, IPPROTO_IP, IP_TOS, &cfg->type_of_service, sizeof(cfg->type_of_service)) < 0)
                return false;
            // Enable receiving TTL/Hop Limit of incoming packets, when possible.
            if (setsockopt(sock->fd, IPPROTO_IP, IP_RECVTTL, &(int){1}, sizeof(int)) < 0)
                return false;
            // Disallow fragmentation
            if (setsockopt(sock->fd, IPPROTO_IP, IP_MTU_DISCOVER, &(int){IP_PMTUDISC_DO}, sizeof(int)) < 0)
                return false;
            break;
        case AF_INET6:
            // Raw sockets receive ICMPv6 errors as packets: the error queue is for DGRAM only.
            if (sock->ai_socktype == SOCK_DGRAM && setsockopt(sock->fd, IPPROTO_IPV6, IPV6_RECVERR, &(int){1}, sizeof(int)) < 0)
                return false;
            // Set hop limit (TTL) if option set.
            if (cfg->time_to_live > 0 && setsockopt(sock->fd, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &cfg->time_to_live, sizeof(cfg->time_to_live)) < 0)
                return false;
            // Set type of service if option set.
            if (cfg->type_of_service > 0 && setsockopt(sock->fd, IPPROTO_IPV6, IPV6_TCLASS, &cfg->type_of_service, sizeof(cfg->type_of_service)) < 0)
                return false;
            // Enable receiving TTL/Hop Limit of incoming packets, when possible.
            if (setsockopt(sock->fd, IPPROTO_IPV6, IPV6_RECVHOPLIMIT, &(int){1}, sizeof(int)) < 0)
                return false;
            // Enable automatic checksum calculation for ICMPv6.
            // On Linux with IPPROTO_ICMPV6, the kernel handles this automatically.
            // Attempting to set IPV6_CHECKSUM explicitly may cause EINVAL.
            /*
            if (setsockopt(sock->fd, IPPROTO_IPV6, IPV6_CHECKSUM, &(int){offsetof(struct icmp6_hdr, icmp6_cksum)}, sizeof(int)) < 0)
                return false;
            */
            break;
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected ai_family.");
            return false;
    }

    return true;
}

sock_t  build_icmp_socket(const int ai_family) {
    const int   resolved_ai_family = resolve_ai_family(ai_family);
    const int   resolved_ai_protocol = resolve_ai_protocol(ai_family);
    int         resolved_ai_socktype;
    int         fd;
    
    // 1. Attempt creating an Unprivileged ICMP socket.
    resolved_ai_socktype = SOCK_DGRAM;
    fd = socket(resolved_ai_family, resolved_ai_socktype, resolved_ai_protocol);

    if (fd < 0) {
        // 2. Attempt creating a raw ICMP socket as fallback.
        errno = 0;
        resolved_ai_socktype = SOCK_RAW;
        fd = socket(resolved_ai_family, resolved_ai_socktype, resolved_ai_protocol);
    }

    return (sock_t) {
        .fd = fd,
        .ai_family = resolved_ai_family,
        .ai_socktype = resolved_ai_socktype,
        .ai_protocol = resolved_ai_protocol,   
    };
}
