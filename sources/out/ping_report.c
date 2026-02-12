/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/02/13 00:38:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_request_line(const pingctx_t *pctx) {
    (void)pctx;
    // if (pctx->mode_verbose)
    //     printf("PING %s (%s): %d data bytes, id %d = %d.\n", pctx->dest.host_operand, pctx->dest.ip, pctx->config.payload_size);
    // else
    //     printf("PING %s (%s): %d data bytes.\n", pctx->dest.host_operand, pctx->dest.ip, pctx->config.payload_size);
}

void    put_ping_reply_line() {

    // printf("%d bytes from %s")
}

void    put_ping_statistics(const pingctx_t *pctx) {
    printf("--- %s ping statistics ---\n", pctx->dest.host_operand);
    const int   a = (pctx->probes.sent - pctx->probes.received)/pctx->probes.sent * 100;
    printf("%d packets transmitted, %d received, %d%%", pctx->probes.sent, pctx->probes.received, a);
    // printf("--- %s ping statistics ---");
    // printf("%d packets transmitted, %d received, %d%% packet loss, time %dms\n");
    // printf("rtt min/avg/max/mdev = %d/%d/%d/%d ms\n");
}