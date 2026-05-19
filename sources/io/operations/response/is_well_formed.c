/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_well_formed.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:13 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/19 04:00:51 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static bool is_well_formed_base_response(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    if (!self->buffer)
        return false;
    if (!self->map.icmp.header)
        return false;

    // typeof(self->map.ip) empty_ip_fields = {0};
    // if (!(memcmp(&self->map.ip, &empty_ip_fields, sizeof(empty_ip_fields)) == 0 && self->ip_packet_length == self->icmp_message_length))
    //     return false;

    // if (self->icmp_message_length < ICMP_MIN_MESSAGE_SIZE || self->icmp_message_length > ICMP_MAX_MESSAGE_SIZE)
    //     return false;
    // if (self->map.ip.header) {
    //     if (self->ip_packet_length < IP_MIN_PACKET_SIZE || self->ip_packet_length > IP_MAX_PACKET_SIZE)
    //         return false;
    // }

    // if (self->ip_packet_length < IP_MIN_PACKET_SIZE || self->ip_packet_length > IP_MAX_PACKET_SIZE)
    //     return false;
    // if (self->icmp_message_length < ICMP_MIN_MESSAGE_SIZE || self->icmp_message_length > ICMP_MAX_MESSAGE_SIZE)
    //     return false;

    // if ((bool)self->map.ip.header != (bool)self->ip_packet_length > 0)
    //     return false;

    // if (!self->map.icmp.header)
    //     return false;

    return true;
}

/* * ============================== EXTERNAL ============================== * */

/** @note `process_ipv4_response` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_well_formed_ipv4_response(const struct response_s *self, const req_t *reference_req, const pingctx_t *pctx) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PCTX(pctx);

    if (!is_well_formed_base_response(self))
        return false;

    self->ops.parse_icmphdr(self->map.icmp.header, self->icmp_message_length);
    

    return true;
}

/** @note `process_ipv4_response` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_well_formed_ipv6_response(const struct response_s *self, const req_t *reference_req, const pingctx_t *pctx) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PCTX(pctx);

    if (!is_well_formed_base_response(self))
        return false;

    return true;
}