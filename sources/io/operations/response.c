/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   response.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:33:31 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/23 19:15:28 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

resp_t   new_response(const sock_t *socket) {
    ASSERT_SOCKET(socket);

    switch(socket->ai_family) {
        case AF_INET:
            return (resp_t) {
                .ops = {
                    .clear = clear_response,
                    .process = process_ipV4_response,
                    .is_well_formed = is_well_formed_ipVx_response,
                    .is_solicited = is_solicited_icmpV4_response,
                    .has_echo_reply_type = has_icmpV4_echo_reply_type,
                    .has_solicited_reply_type = has_icmpV4_solicited_reply_type,
                    .is_well_formed_iphdr = is_well_formed_ipV4_hdr,
                    .is_well_formed_icmphdr = is_well_formed_icmpV4_hdr,
                    .parse_iphdr = parse_ipV4_hdr,
                    .parse_icmphdr = parse_icmpV4_hdr,
                },
            };
        case AF_INET6:
            return (resp_t) {
                .ops = {
                    .clear = clear_response,
                    .process = process_ipV6_response,
                    .is_well_formed = is_well_formed_ipVx_response,
                    .is_solicited = is_solicited_icmpV6_response,
                    .has_echo_reply_type = has_icmpV6_echo_reply_type,
                    .has_solicited_reply_type = has_icmpV6_solicited_reply_type,
                    .is_well_formed_iphdr = is_well_formed_ipV6_hdr,
                    .parse_iphdr = parse_ipV6_hdr,
                    .is_well_formed_icmphdr = is_well_formed_icmpV6_hdr,
                    .parse_icmphdr = parse_icmpV6_hdr,
                },
            };
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected socket ai_family.");
            return (resp_t){0};
    }
}
