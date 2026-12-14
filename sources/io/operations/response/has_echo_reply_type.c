/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   has_echo_reply_type.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/18 10:23:06 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/21 19:28:10 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    has_icmpV4_echo_reply_type(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    struct icmphdr  icmp4hdr = {0};
    memcpy(&icmp4hdr, self->map.icmp.header, sizeof(icmp4hdr));

    return icmp4hdr.type == ICMP_ECHOREPLY && icmp4hdr.code == 0;
}

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    has_icmpV6_echo_reply_type(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    struct icmp6_hdr    icmp6hdr = {0};
    memcpy(&icmp6hdr, self->map.icmp.header, sizeof(icmp6hdr));

    return icmp6hdr.icmp6_type == ICMP6_ECHO_REPLY && icmp6hdr.icmp6_code == 0;
}