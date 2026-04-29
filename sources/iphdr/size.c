/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   size.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:56:28 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 23:41:41 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping_iphdr.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

size_t  get_iphdr_size(const int ai_family) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);

    switch (ai_family) {
        case AF_INET:
            return IP4_HEADER_SIZE;
        case AF_INET6:
            return IP6_HEADER_SIZE;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}
