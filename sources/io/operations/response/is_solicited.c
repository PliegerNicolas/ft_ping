/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   is_solicited.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:11 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 01:53:12 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/** @note Linux delivers packets for an unspecified address (`0.0.0.0`, `::`) to loopback. */
static bool is_target_ip(const netaddr_t *addr, const netaddr_t *target) {
    if (is_same_ip(addr, target))
        return true;
    if (addr->sockaddr.ss_family != target->sockaddr.ss_family)
        return false;

    switch (target->sockaddr.ss_family) {
        case AF_INET: {
            const struct sockaddr_in    *a4 = (const struct sockaddr_in *)&addr->sockaddr;
            const struct sockaddr_in    *t4 = (const struct sockaddr_in *)&target->sockaddr;
            return t4->sin_addr.s_addr == htonl(INADDR_ANY) && a4->sin_addr.s_addr == htonl(INADDR_LOOPBACK);
        }
        case AF_INET6: {
            const struct sockaddr_in6   *a6 = (const struct sockaddr_in6 *)&addr->sockaddr;
            const struct sockaddr_in6   *t6 = (const struct sockaddr_in6 *)&target->sockaddr;
            return IN6_IS_ADDR_UNSPECIFIED(&t6->sin6_addr) && IN6_IS_ADDR_LOOPBACK(&a6->sin6_addr);
        }
        default:
            return false;
    }
}

/** Raw sockets also see the errors about other programs' traffic (e.g. UDP to the same host). */
static bool is_echo_request(const ipXhdr_t *iphdr, const icmpXhdr_t *icmphdr) {
    if (iphdr->version == V4)
        return iphdr->protocol == IPPROTO_ICMP && icmphdr->type == ICMP_ECHO;
    return iphdr->protocol == IPPROTO_ICMPV6 && icmphdr->type == ICMP6_ECHO_REQUEST;
}

static solicitation_t   is_solicited_icmpVx_response(const struct response_s *self, const req_t *reference_req, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PIO(pio);

    const icmpXhdr_t    ref_icmphdr = reference_req->ops.parse_icmphdr(reference_req->map.icmp.header, reference_req->icmp_msg_length);
    const icmpXhdr_t    resp_icmphdr = self->ops.parse_icmphdr(self->map.icmp.header, self->icmp_message_length);

    if (self->ops.has_solicited_reply_type(self)) {
        if (self->ops.has_echo_reply_type(self)) {
            if (!is_target_ip(&self->sender, pio->dest.addr))
                return IS_UNSOLICITED;
            if (pio->ops.uses_icmp_unprivileged_dgram_socket(pio)) // With unprivileged dgram ICMP sockets, the kernel can overwritte the ident so we cannot reliably verify it.
                return IS_SOLICITED;
            else if (pio->ops.uses_icmp_raw_socket(pio))
                return ref_icmphdr.id == resp_icmphdr.id ? IS_SOLICITED : IS_UNSOLICITED;
        } else {
            assert(self->map.icmp.payload_start && self->map.icmp.payload_end && self->map.icmp.payload_end > self->map.icmp.error_payload.src_icmphdr);
            const size_t        embedded_icmpmsg_length = self->map.icmp.payload_end - self->map.icmp.error_payload.src_icmphdr;
            const icmpXhdr_t    embedded_icmphdr = self->ops.parse_icmphdr(self->map.icmp.error_payload.src_icmphdr, embedded_icmpmsg_length);
            const size_t        embedded_ip_packet_length = self->map.icmp.payload_end - self->map.icmp.error_payload.src_iphdr;
            const ipXhdr_t      embedded_iphdr = self->ops.parse_iphdr(self->map.icmp.error_payload.src_iphdr, embedded_ip_packet_length);

            if (!is_target_ip(&embedded_iphdr.dest, pio->dest.addr) || !is_echo_request(&embedded_iphdr, &embedded_icmphdr))
                return IS_UNSOLICITED;

            if (pio->ops.uses_icmp_unprivileged_dgram_socket(pio)) // With unprivileged dgram ICMP sockets, the kernel can overwritte the ident so we cannot reliably verify it.
                return IS_SOLICITED_ERROR;
            else if (pio->ops.uses_icmp_raw_socket(pio))
                return ref_icmphdr.id == embedded_icmphdr.id ? IS_SOLICITED_ERROR : IS_UNSOLICITED;
        }
    }

    return IS_UNSOLICITED;
}

/* * ============================== EXTERNAL ============================== * */

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
solicitation_t  is_solicited_icmpV4_response(const struct response_s *self, const req_t *reference_req, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PIO(pio);
    assert(self->ops.is_well_formed_icmphdr(self->map.icmp.header, self->icmp_message_length, NULL) == IS_WELL_FORMED);

    return is_solicited_icmpVx_response(self, reference_req, pio);
}

/** @note `self->ops.process` ensures that each set `ptr` is within bounds and references a valid memory region for the intended data. */
solicitation_t  is_solicited_icmpV6_response(const struct response_s *self, const req_t *reference_req, const pingio_t *pio) {
    ASSERT_RESPONSE(self);
    ASSERT_REQUEST(reference_req);
    ASSERT_PIO(pio);
    assert(self->ops.is_well_formed_icmphdr(self->map.icmp.header, self->icmp_message_length, NULL) == IS_WELL_FORMED);

    return is_solicited_icmpVx_response(self, reference_req, pio);
}
