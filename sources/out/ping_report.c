/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/22 23:53:55 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_init_line(const pingctx_t *pctx) {
    assert(pctx);

    const char      *host_operand = pctx->dest.input_host;
    // const char      *fqdn_str = pctx->dest.resolved_fqdn;
    const char      *ip_str = pctx->dest.resolved_ip;
    const size_t    icmp_payload_size = pctx->config.payload_size; // Stored as an int. We know it's always positive through options validation.
    const size_t    packet_size = icmp_payload_size + get_icmphdr_size(pctx->socket->ai_family) + get_iphdr_size(pctx->socket->ai_family);
    const uint16_t  ident = pctx->config.ident;

    if (pctx->mode_verbose)
        printf("PING %s (%s): %ld(%ld) data bytes, id %#x = %d\n", host_operand, ip_str, icmp_payload_size, packet_size, ident, ident);
    else
        printf("PING %s (%s): %ld(%ld) data bytes\n", host_operand, ip_str, icmp_payload_size, packet_size);
}

void    put_ping_reply_line(const pingctx_t *pctx) {
    assert(pctx);
    assert(pctx->probes.sent > 0);
    assert(timespec_cmp(pctx->timers.last_received_probe_time, (struct timespec){0}) > 0);
    assert(timespec_cmp(pctx->timers.last_received_probe_time, pctx->timers.last_sent_probe_time) >= 0);

    const size_t    icmp_payload_bytes = pctx->config.payload_size; // Stored as an int. We know it's always positive through options validation.
    const size_t    icmphdr_size = get_icmphdr_size(pctx->socket->ai_family);
    const char      *fqdn_str = pctx->dest.resolved_fqdn;
    const char      *ip_str = pctx->dest.resolved_ip;
    const size_t    icmpseq = pctx->probes.sent - 1;
    const size_t    ttl = pctx->stats.last_received_ttl;
    const double    rtt = timespec_to_ms(timespec_sub(pctx->timers.last_received_probe_time, pctx->timers.last_sent_probe_time));

    if (pctx->mode_numeric)
        printf("%zu bytes from %s: icmp_seq=%zu ttl=%zu time=%0.3f ms\n", icmphdr_size + icmp_payload_bytes, ip_str, icmpseq, ttl, rtt);
    else
        printf("%zu bytes from %s (%s): icmp_seq=%zu ttl=%zu time=%0.3f ms\n", icmphdr_size + icmp_payload_bytes, fqdn_str, ip_str, icmpseq, ttl, rtt);
}

void    put_ping_statistics(const pingctx_t *pctx) {
    assert(pctx);

    const size_t    lost_packets = pctx->probes.sent - pctx->probes.received;
    const double    packet_loss_percentage = pctx->probes.sent > 0 ? (double)lost_packets * 100.0 / (double)pctx->probes.sent : 0.0;
    const double    rtt_stddev = calc_rtt_stddev(pctx->stats.rtt_smean, pctx->stats.rtt_avg, pctx->probes.received);

    printf("\n--- %s ping statistics ---\n", pctx->dest.input_host);
    printf("%u packets transmitted, %u received, %g%% packet loss\n", pctx->probes.sent, pctx->probes.received, packet_loss_percentage);
    if (pctx->probes.received > 0)
        printf("round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n", pctx->stats.rtt_min, pctx->stats.rtt_avg, pctx->stats.rtt_max, rtt_stddev);
}