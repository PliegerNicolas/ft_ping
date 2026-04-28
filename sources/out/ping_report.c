/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 01:34:57 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_init_line(const pingctx_t *pctx) {
    assert(pctx);

    const size_t    packet_size = pctx->config.payload_size + get_icmphdr_size(pctx->socket->ai_family) + get_iphdr_size(pctx->socket->ai_family);

    if (pctx->mode_verbose) {
        const char *fmt = "PING %s (%s): %ld(%ld) data bytes, id %#x = %d\n";
        printf(fmt, pctx->dest.input_host, pctx->dest.resolved_ip, pctx->config.payload_size, packet_size, pctx->config.ident, pctx->config.ident);
    } else {
        const char *fmt = "PING %s (%s): %ld(%ld) data bytes\n";
        printf(fmt, pctx->dest.input_host, pctx->dest.resolved_ip, pctx->config.payload_size, packet_size);
    }
}

void    put_ping_send_line(const pingctx_t *pctx) {
    assert(pctx);

    if (pctx->mode_flood)
        putchar('.');
}

void    put_ping_reply_line(const pingctx_t *pctx) {
    assert(pctx && pctx->probes.sent > 0);
    assert(timespec_cmp(pctx->timers.last_received_probe_time, (struct timespec){0}) > 0);

    const size_t    icmp_msg_size = pctx->config.payload_size + get_icmphdr_size(pctx->socket->ai_family);
    const size_t    icmpseq = pctx->probes.sent - 1; // Because `pctx->probes.sent` has already been incremented by the caller.
    const double    rtt_time = timespec_to_ms(timespec_sub(pctx->timers.last_received_probe_time, pctx->timers.last_sent_probe_time));

    if (pctx->mode_flood)
        putchar('\b');
    else if (pctx->mode_numeric) {
        const char *fmt = "%zu bytes from %s: icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
        printf(fmt, icmp_msg_size, pctx->dest.resolved_ip, icmpseq, pctx->stats.last_received_ttl, rtt_time);
    } else {
        const char *fmt = "%zu bytes from %s (%s): icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
        printf(fmt, icmp_msg_size, pctx->dest.resolved_fqdn, pctx->dest.resolved_ip, icmpseq, pctx->stats.last_received_ttl, rtt_time);
    }
}

void    put_ping_statistics(const pingctx_t *pctx) {
    assert(pctx);

    printf("\n--- %s ping statistics ---\n", pctx->dest.input_host);

    const double packet_loss_percentage = (pctx->probes.sent > 0)
        ? ((double)(pctx->probes.sent - pctx->probes.received) * 100.0) / (double)pctx->probes.sent
        : 0.0;
    const char *fmt = "%u packets transmitted, %u received, %g%% packet loss\n";
    printf(fmt, pctx->probes.sent, pctx->probes.received, packet_loss_percentage);

    if (pctx->probes.received > 0) {
        const char *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
        const double rtt_stddev = calc_rtt_stddev(pctx->stats.rtt_smean, pctx->stats.rtt_avg, pctx->probes.received);
        printf(fmt, pctx->stats.rtt_min, pctx->stats.rtt_avg, pctx->stats.rtt_max, rtt_stddev);
    }
}