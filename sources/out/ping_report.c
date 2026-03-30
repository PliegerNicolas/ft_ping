/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/03/30 20:36:24 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_init_line(const pingctx_t *pctx) {
    if (pctx->mode_verbose) {
        printf("PING %s (%s): %d data bytes, id %#x = %d\n", pctx->dest.host_operand, pctx->dest.ip, pctx->config.payload_size, pctx->config.ident, pctx->config.ident);
    } else {
        printf("PING %s (%s): %d data bytes\n", pctx->dest.host_operand, pctx->dest.ip, pctx->config.payload_size);
    }
}

void    put_ping_reply_line(const pingctx_t *pctx) {
    const unsigned int  seq_num = MAX(pctx->probes.sent - 1, 0); // -1 as it has already been incremented.
    const double        ms = timespec_to_ms(timespec_sub(pctx->stats.last_received_probe_time, pctx->stats.last_sent_probe_time));
    size_t              icmp_msg_bytes = pctx->config.payload_size;

    switch (pctx->socket->ai_family) {
        case AF_INET:
            icmp_msg_bytes += ICMP4_HEADER_SIZE;
            break;
        case AF_INET6:
            icmp_msg_bytes += ICMP6_HEADER_SIZE;
            break;
        default:
            break;
    }

    // ttl: retrieve from response.
    printf("%zu bytes from %s: icmp_seq=%u ttl=%u time=%0.3f ms\n", icmp_msg_bytes, pctx->dest.ip, seq_num, 0, ms);
}

void    put_ping_statistics(const pingctx_t *pctx) {
    (void)pctx;
    // size_t  packet_loss_percent = pctx->probes.sent > 0 ? pctx->probes.received * 100 / pctx->probes.sent : 0;
    // size_t  packet_received_percent = pctx->probes.sent > 0 ? pctx->probes.received * 100 / pctx->probes.sent : 0; 
    const size_t    lost_packets = pctx->probes.sent - pctx->probes.received;
    const size_t    packet_loss_percentage = pctx->probes.sent > 0 ? lost_packets * 100 / pctx->probes.sent : 0;
    const double    rtt_stddev = calc_rtt_stddev(pctx->stats.rtt_smean, pctx->stats.rtt_avg, pctx->probes.received);

    printf("--- %s ping statistics ---\n", pctx->dest.host_operand);
    printf("%u packets transmitted, %u received, %lu%% packet loss\n", pctx->probes.sent, pctx->probes.received, packet_loss_percentage);
    if (pctx->probes.received > 0)
        printf("round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n", pctx->stats.rtt_min, pctx->stats.rtt_avg, pctx->stats.rtt_max, rtt_stddev);
}