/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:39:19 by nplieger          #+#    #+#             */
/*   Updated: 2026/01/14 01:36:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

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

/* * ============================== EXTERNAL ============================== * */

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
