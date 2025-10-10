/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/13 02:51:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/13 03:02:16 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

static bool is_addrinfo_icmp_capable(const struct addrinfo *ai) {   
    assert(ai);
    
    int family_ok = 0 |
        (ai->ai_family == AF_INET) |
        (ai->ai_family == AF_INET6);

    int sock_ok = 0 |
        (ai->ai_socktype == SOCK_RAW) |
        (ai->ai_socktype == SOCK_DGRAM);

    int proto_ok = 0 |
        (ai->ai_family == AF_INET && (ai->ai_protocol == 0 || ai->ai_protocol == IPPROTO_ICMP)) |
        (ai->ai_family == AF_INET6 && (ai->ai_protocol == 0 || ai->ai_protocol == IPPROTO_ICMPV6));

    return family_ok && sock_ok && proto_ok;
}

static int  infer_sock_protocol(const int ai_family) {
    switch (ai_family) {
        case AF_INET:
            return IPPROTO_ICMP;
        case AF_INET6:
            return IPPROTO_ICMPV6;
        default:
            return IPPROTO_ICMP;
    }
}

/* * ============================== EXTERNAL ============================== * */

/**
 * @brief Creates an ICMP-capable socket from addrinfo.
 * @note Sets errno through `socket()`.
 * @warning The returned socket may still fail to send ICMP packets.
 * @return Socket fd on success, -1 if not ICMP-capable or socket fails.
*/
int create_icmp_socket(const struct addrinfo *ai) {
    assert(ai);
    if (!is_addrinfo_icmp_capable(ai))
        return -1;
    const int fd = socket(ai->ai_family, ai->ai_socktype, infer_sock_protocol(ai->ai_family));
    return fd >= 0 ? fd : -1;
}