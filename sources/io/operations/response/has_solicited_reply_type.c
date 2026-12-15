/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   has_solicited_reply_type.c                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/21 16:17:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/06/30 13:29:13 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    has_icmpV4_solicited_reply_type(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    struct icmphdr  icmp4hdr = {0};
    memcpy(&icmp4hdr, self->map.icmp.header, sizeof(icmp4hdr));

    return self->ops.has_echo_reply_type(self) || (
        icmp4hdr.type == ICMP_DEST_UNREACH ||
        icmp4hdr.type == ICMP_SOURCE_QUENCH ||
        icmp4hdr.type == ICMP_TIME_EXCEEDED ||
        icmp4hdr.type == ICMP_PARAMETERPROB ||
        icmp4hdr.type == ICMP_REDIRECT);
}

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    has_icmpV6_solicited_reply_type(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    struct icmp6_hdr    icmp6hdr = {0};
    memcpy(&icmp6hdr, self->map.icmp.header, sizeof(icmp6hdr));

    return self->ops.has_echo_reply_type(self) || (
            icmp6hdr.icmp6_type == ICMP6_DST_UNREACH ||
            icmp6hdr.icmp6_type == ICMP6_PACKET_TOO_BIG ||
            icmp6hdr.icmp6_type == ICMP6_TIME_EXCEEDED ||
            icmp6hdr.icmp6_type == ICMP6_PARAM_PROB);
}
