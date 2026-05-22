/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:39:22 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/22 10:03:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

req_t   new_request(const sock_t *socket) {
    ASSERT_SOCKET(socket);

    switch(socket->ai_family) {
        case AF_INET:
            return (req_t) {
                .ops = {
                    .clear = clear_request,
                    .init = init_icmpV4_request,
                    .upsert = upsert_icmpV4_request,
                    .send = send_request,
                    .parse_icmphdr = parse_icmpV4_hdr,
                },
            };
        case AF_INET6:
            return (req_t) {
                .ops = {
                    .clear = clear_request,
                    .init = init_icmpV6_request,
                    .upsert = upsert_icmpV6_request,
                    .send = send_request,
                    .parse_icmphdr = parse_icmpV6_hdr,
                },
            };
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected socket ai_family.");
            return (req_t){0};
    }
}
