/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   net.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/10 23:08:24 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/22 15:18:51 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    resolve_ip(const int ai_family, const struct sockaddr_storage *addr, char *ip_str, const size_t ip_str_size) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);
    assert(addr && ip_str);
    assert(ip_str_size == INET6_ADDRSTRLEN);

    switch (ai_family) {
        case AF_INET:
            if (!inet_ntop(ai_family, &((struct sockaddr_in *)addr)->sin_addr, ip_str, ip_str_size))
                memset(ip_str, 0, ip_str_size);
            break;
        case AF_INET6:
            if (!inet_ntop(ai_family, &((struct sockaddr_in6 *)addr)->sin6_addr, ip_str, ip_str_size))
                memset(ip_str, 0, ip_str_size);
            break;
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected ai_family.");
            break;
    }
}

/** @warning Valgrind can notify still reachable memory due to `getnameinfo()`. */
void    resolve_fqdn(const struct sockaddr_storage *addr, const socklen_t addrlen, char *host_str, const size_t host_str_size) {
    assert(addr && host_str);
    assert(host_str_size == NI_MAXHOST);
    if (getnameinfo((const struct sockaddr *)addr, addrlen, host_str, host_str_size, NULL, 0, NI_NAMEREQD) != 0)
        memset(host_str, 0, host_str_size);
}

void    netaddr_to_ip(const netaddr_t *netaddr, char *ip_str, const size_t ip_str_size) {
    assert(netaddr);
    assert(netaddr->sockaddr.ss_family == AF_INET || netaddr->sockaddr.ss_family == AF_INET6);
    assert(ip_str && ip_str_size == INET6_ADDRSTRLEN);
    
    const int   ai_family = netaddr->sockaddr.ss_family;

    switch (ai_family) {
        case AF_INET:
            if (!inet_ntop(ai_family, &((struct sockaddr_in *)&netaddr->sockaddr)->sin_addr, ip_str, ip_str_size))
                memset(ip_str, 0, ip_str_size);
            break;
        case AF_INET6:
            if (!inet_ntop(ai_family, &((struct sockaddr_in6 *)&netaddr->sockaddr)->sin6_addr, ip_str, ip_str_size))
                memset(ip_str, 0, ip_str_size);
            break;
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected ai_family.");
            break;
    }
}
