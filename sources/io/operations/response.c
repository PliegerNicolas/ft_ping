/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   response.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:33:31 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 21:14:02 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

static bool map_response_ops(const sock_t *socket, resp_t *response) {
    ASSERT_SOCKET(socket);
    assert(response);

    switch(socket->ai_family) {
        case AF_INET:
            response->ops.clear = clear_response;
            response->ops.process = process_ipV4_response;
            response->ops.is_well_formed = is_well_formed_ipVx_response;
            response->ops.is_solicited = is_solicited_icmpV4_response;
            response->ops.has_echo_reply_type = has_icmpV4_echo_reply_type;
            response->ops.has_solicited_reply_type = has_icmpV4_solicited_reply_type;
            response->ops.is_well_formed_iphdr = is_well_formed_ipV4_hdr;
            response->ops.is_well_formed_icmphdr = is_well_formed_icmpV4_hdr;
            response->ops.parse_iphdr = parse_ipV4_hdr;
            response->ops.parse_icmphdr = parse_icmpV4_hdr;
            return true;
        case AF_INET6:
            response->ops.clear = clear_response;
            response->ops.process = process_ipV6_response;
            response->ops.is_well_formed = is_well_formed_ipVx_response;
            response->ops.is_solicited = is_solicited_icmpV6_response;
            response->ops.has_echo_reply_type = has_icmpV6_echo_reply_type;
            response->ops.has_solicited_reply_type = has_icmpV6_solicited_reply_type;
            response->ops.is_well_formed_iphdr = is_well_formed_ipV6_hdr;
            response->ops.is_well_formed_icmphdr = is_well_formed_icmpV6_hdr;
            response->ops.parse_iphdr = parse_ipV6_hdr;
            response->ops.parse_icmphdr = parse_icmpV6_hdr;
            return true;
        default:
            assert(0 && "Unexpected socket ai_family.");
            errno = EAFNOSUPPORT;
            return false;
    }
}

/* * ============================== EXTERNAL ============================== * */

resp_t  *del_response(resp_t *resp) {
    ASSERT_BASE_RESPONSE(resp);

    memset(resp, 0, sizeof(*resp));
    return resp;
}

resp_t   new_response(const sock_t *socket) {
    ASSERT_SOCKET(socket);

    resp_t  response = {0};

    if (!map_response_ops(socket, &response))
        return *del_response(&response);

    return response;
}
