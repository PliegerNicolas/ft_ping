/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket_config.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/17 02:05:12 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/17 02:23:18 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

static int  pick_ai_family(const int ai_family) {
    switch(ai_family) {
        case AF_INET:
            return AF_INET;
        case AF_INET6:
            return AF_INET6;
        default:
            return AF_INET;
    }
}

static inline int   pick_ai_socktype(const int ai_socktype) {
    switch(ai_socktype) {
        case SOCK_DGRAM:
            return SOCK_DGRAM;
        default:
            return SOCK_RAW;
    }
}

static int  pick_ai_protocol(const int ai_family) {
    switch(ai_family) {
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
 * @brief Builds an optimistic ICMP socket config (`sockcfg_t`).
 * @note Socket creation may fail due to insufficient permissions.
 * @return A `sockcfg_t` assuming most optimal permissions.
*/
sockcfg_t   build_optimistic_icmp_socket_config(const int ai_family, const int ai_socktype) {
    return (sockcfg_t) {
        .family = pick_ai_family(ai_family),
        .type = pick_ai_socktype(ai_socktype),
        .protocol = pick_ai_protocol(ai_family),
    };
};