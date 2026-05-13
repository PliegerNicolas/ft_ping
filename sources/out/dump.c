/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dump.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/12 10:43:13 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/12 11:09:50 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/* UTILS */

void    dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size) {
    assert(buffer);

    if (!buffer || buffer_len == 0)
        return;

    for (size_t i = 0; i < buffer_len; i++) {
        printf("%02x", buffer[i]);
        if (group_size && (i + 1) % group_size == 0 && (i + 1) < buffer_len)
            printf(" ");
    }
    printf("\n");
}

/* MAIN */

void    dump_iphdr(const pingctx_t *pctx, const iphdr_t *iphdr) {
    ASSERT_PCTX(pctx);
    ASSERT_IPHDR(iphdr);

    printf("IP Hdr Dump:\n");
}

void    dump_icmphdr(const pingctx_t *pctx, const icmphdr_t *icmphdr) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPHDR(icmphdr);

    printf("ICMP: \n");
}

void    dump_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(icmpmsg);
}
