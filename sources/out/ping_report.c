/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/01 00:09:04 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_init_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx); // better this
    assert(icmpmsg); // better this

    const size_t    packet_size = icmpmsg->length + get_iphdr_size(pctx->config.socket->ai_family);

    if (pctx->config.mode_verbose) {
        const char *fmt = "PING %s (%s): %ld(%ld) data bytes, id %#x = %d\n";
        printf(fmt, pctx->config.dest.input_host, pctx->state.host_info.ip, pctx->config.params.icmp_payload_size, packet_size, pctx->config.params.ident, pctx->config.params.ident);
    } else {
        const char *fmt = "PING %s (%s): %ld(%ld) data bytes\n";
        printf(fmt, pctx->config.dest.input_host, pctx->state.host_info.ip, pctx->config.params.icmp_payload_size, packet_size);
    }
}

void    put_ping_send_line(const pingctx_t *pctx) {
    assert(pctx);

    if (pctx->config.mode_flood)
        putchar('.');
}

void    put_ping_reply_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx && pctx->state.probes.sent > 0);
    assert(timespec_cmp(pctx->state.timers.last_received_probe_time, TIMESPEC_ZERO) > 0);

    const size_t    icmp_msg_size = pctx->config.params.icmp_payload_size + icmpmsg->header_len;
    const size_t    icmpseq = pctx->state.probes.sent - 1; // Because `pctx->probes.sent` has already been incremented by the caller.
    const double    rtt_time = timespec_to_ms(timespec_sub(pctx->state.timers.last_received_probe_time, pctx->state.timers.last_sent_probe_time));

    if (pctx->config.mode_flood)
        putchar('\b');
    else if (pctx->config.mode_numeric) {
        const char *fmt = "%zu bytes from %s: icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
        printf(fmt, icmp_msg_size, pctx->state.host_info.ip, icmpseq, pctx->state.rtt.last_received, rtt_time);
    } else {
        const char *fmt = "%zu bytes from %s (%s): icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
        printf(fmt, icmp_msg_size, pctx->state.host_info.fqdn, pctx->state.host_info.ip, icmpseq, pctx->state.rtt.last_received, rtt_time);
    }
}

void    put_ping_statistics(const pingctx_t *pctx) {
    assert(pctx);

    printf("\n--- %s ping statistics ---\n", pctx->config.dest.input_host);

    const double packet_loss_percentage = (pctx->state.probes.sent > 0)
        ? ((double)(pctx->state.probes.sent - pctx->state.probes.received) * 100.0) / (double)pctx->state.probes.sent
        : 0.0;
    const char *fmt = "%u packets transmitted, %u received, %g%% packet loss\n";
    printf(fmt, pctx->state.probes.sent, pctx->state.probes.received, packet_loss_percentage);

    if (pctx->state.probes.received > 0) {
        const char *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
        const double rtt_stddev = calc_rtt_stddev(pctx->state.rtt.smean, pctx->state.rtt.avg, pctx->state.probes.received);
        printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, rtt_stddev);
    }
}