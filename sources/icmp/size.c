/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   size.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/09 18:17:23 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/09 20:03:37 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note They are supposed to always be the same size but it's just for clarity. */
size_t  get_icmphdr_size(const int ai_family) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);

    switch (ai_family) {
        case AF_INET:
            return ICMP4_HEADER_SIZE;
        case AF_INET6:
            return ICMP6_HEADER_SIZE;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}
