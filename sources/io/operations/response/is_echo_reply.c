/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_echo_reply.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/18 10:23:06 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/19 12:19:55 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_ipv4_echo_reply(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;
    return icmp4hdr->type == ICMP_ECHOREPLY && icmp4hdr->code == 0;
}

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
bool    is_ipv6_echo_reply(const struct response_s *self) {
    ASSERT_RESPONSE(self);

    const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;
    return icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY && icmp6hdr->icmp6_code == 0;
}