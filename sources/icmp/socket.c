/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:39:19 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 05:37:40 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* Pick */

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

static int  resolve_ai_socktype(const int ai_socktype) {
    switch(ai_socktype) {
        case SOCK_DGRAM:
            return SOCK_DGRAM;
        case SOCK_RAW:
            return SOCK_RAW;
        default:
            return SOCK_RAW;
    }
}

static int  resolve_ai_protocol(const int ai_family) {
    switch(ai_family) {
        case AF_INET6:
        return IPPROTO_ICMPV6;
        case AF_INET:
            return IPPROTO_ICMP;
        default:
            return IPPROTO_ICMP;
    }
}

/* Sockets */

/**
 * @returns 0 On success, and a negative value on failure.
*/
static int  set_icmp_socket_options(const config_t *restrict config, const sock_t *sock) {
    assert(config && sock);
    assert(sock->fd >= 0);

    // Not POSIX; not portable.
    // if (setsockopt(sock->fd, SOL_SOCKET, SO_TIMESTAMP, &v, sizeof(v)) < 0)
    //     return -1;

    // Consider what values to pass.
    // if (setsockopt(sock->fd, SOL_SOCKET, SO_SNDBUF, 0, 0) < 0)
    //     return -1;

    {
        // Prevent blocking forever on sends.
        // TODO: adjust for "config->interval" if shorter. Else default set to 1s.
        struct timeval  tv = { .tv_sec = 1, .tv_usec = 0 };
        if (setsockopt(sock->fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) < 0)
            return -1;
            
        // TODO: Skip blocking on "concig->interval" if set via SO_RCVTIMEO ?
    }


    if (config->rtf_debug && setsockopt(sock->fd, SOL_SOCKET, SO_DEBUG, &(int){1}, sizeof(int)) < 0)
        return -1;

    // For debugging: ip route get [IP], ip addr, arping [IP], ip neigh show | grep [IP]
    if (config->rtf_ignore_routing && setsockopt(sock->fd, SOL_SOCKET, SO_DONTROUTE, &(int){1}, sizeof(int)) < 0)
        return -1;

    switch (sock->ai_family) {
        case AF_INET:
            if (config->hop_limit > 0 && setsockopt(sock->fd, IPPROTO_IP, IP_TTL, &config->hop_limit, sizeof(config->hop_limit)) < 0)
                return -1;
            if (config->type_of_system > 0 && setsockopt(sock->fd, IPPROTO_IP, IP_TOS, &config->type_of_system, sizeof(config->type_of_system)) < 0)
                return -1;
            break;
        case AF_INET6:
            if (config->hop_limit > 0 && setsockopt(sock->fd, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &config->hop_limit, sizeof(config->hop_limit)) < 0)
                return -1;
            if (config->type_of_system > 0 && setsockopt(sock->fd, IPPROTO_IPV6, IPV6_TCLASS, &config->type_of_system, sizeof(config->type_of_system)) < 0)
                return -1;
            break;
        default:
            break;
    }

    return 0;
}

/* * ============================== EXTERNAL ============================== * */

/**
 * @brief Creates a ICMP-compatible socket.
 * @param ai_family Socket family (cf. `struct addrinfo` after `getaddrinfo()` call).
 * @param ai_socktype Socket type (cf. `struct addrinfo` after `getaddrinfo()` call).
 * @param last_errno Integer pointer to which to return the last notified errno in the function.
 * @note If unprivileged DGRAM ICMP socket aren't allowed, it attempts to create a SOCK_RAW socket as fallback.
 * @return `sock.fd >= 0` indicates success, otherwise failure.
*/
sock_t  build_icmp_socket(const config_t *restrict config, const int ai_family, const int ai_socktype, int *last_errno) {
    assert(config);
    assert(last_errno);

    sock_t  sock = {
        .fd = -1,
        .ai_family = resolve_ai_family(ai_family),
        .ai_socktype = resolve_ai_socktype(ai_socktype),
        .ai_protocol = resolve_ai_protocol(ai_family),
    };

    // Attempt unprivileged ICMP socket first.
    if (sock.fd < 0 && sock.ai_socktype == SOCK_DGRAM) {
        sock.fd = socket(sock.ai_family, sock.ai_socktype, sock.ai_protocol);
        if (sock.fd < 0) {
            errno = 0; // Error is ignored as we have a fallback solution.
            sock.ai_socktype = SOCK_RAW; // Attempt SOCK_RAW next.
        }
    }

    // Attempt raw ICMP socket (as fallback if necessary).
    if (sock.fd < 0 && sock.ai_socktype == SOCK_RAW) {
        sock.fd = socket(sock.ai_family, sock.ai_socktype, sock.ai_protocol);
        *last_errno = errno;
    }

    if (sock.fd >= 0 && set_icmp_socket_options(config, &sock) < 0) {
        *last_errno = errno;
        close(sock.fd);
        sock.fd = -1;
    }

    return sock;
}
