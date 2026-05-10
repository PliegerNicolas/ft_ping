/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/09 15:58:00 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_init_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    assert(pctx);
    assert(icmpmsg);
    assert(icmpmsg->length >= ICMP_MIN_MESSAGE_SIZE && icmpmsg->length < ICMP_MAX_MESSAGE_SIZE);

    const char      *input_host = pctx->config.dest.input_host;
    const char      *ip = pctx->state.host_info.ip;
    const size_t    icmp_packet_size = icmpmsg->length + get_iphdr_size(pctx->config.socket->ai_family);
    const size_t    icmp_payload_size = pctx->config.params.icmp_payload_size;
    const uint16_t  ident = pctx->config.params.ident;

    if (pctx->config.mode_verbose) {
        const char  *fmt = "PING: %s (%s): %ld(%ld) data bytes, id %#x = %d\n";
        printf(fmt, input_host, ip, icmp_packet_size, icmp_payload_size, ident, ident);
    } else {
        const char  *fmt = "PING: %s (%s): %ld(%ld) data bytes\n";
        printf(fmt, input_host, ip, icmp_packet_size, icmp_payload_size);
    }
}

void    put_ping_send_line(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);

    if (pctx->config.mode_flood)
        putchar('.');
}

void    put_ping_response_line(const pingctx_t *pctx, const icmpresp_t *icmpresp, const iphdr_t *rcvd_iphdr) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);
    assert(icmpresp);
    assert(icmpresp->length >= ICMP_MIN_MESSAGE_SIZE && icmpresp->length < ICMP_MAX_MESSAGE_SIZE);
    assert(rcvd_iphdr);

    // 92 bytes from cloud66.net15.fr (54.37.149.18): Destination Port Unreachable
    // IP Hdr Dump:
    //  4500 0054 05f7 4000 3f01 be66 ac12 0002 3625 9512 
    // Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src	Dst	Data
    //  4  5  00 0054 05f7   2 0000  3f  01 be66 172.18.0.2  54.37.149.18 
    // ICMP: type 8, code 0, size 64, id 0x003c, seq 0x0000


    if (!icmpresp->state.is_valid) {
        return;
    }

    if (pctx->config.mode_flood) {
        putchar('\b'); // Deletes the '.' written by `put_ping_send_line()`.
    } else {
        const size_t    icmpmsg_size = icmpresp->overlay.header_len + (icmpresp->overlay.payload ? pctx->config.params.icmp_payload_size : 0);
        const char      *ip = pctx->state.host_info.ip;
        const char      *fqdn = *pctx->state.host_info.fqdn ? pctx->state.host_info.fqdn : NULL;
        const uint16_t  seqnum = extract_seqnum_from_icmpresp(pctx, icmpresp); // -1 maybe ?
        const int       ttl = icmpresp->netinfo.hop_limit;
        const double    rtt_time = timespec_to_ms(timespec_sub(icmpresp->timers.rcvd_time, icmpresp->timers.sent_time));


        if (pctx->config.mode_numeric) {
            const char  *fmt = "%zu bytes from %s: icmp_seq=%zu ttl=%zu time=%0.3f ms";
            printf(fmt, icmpmsg_size, ip, seqnum, ttl, rtt_time);
        } else {
            const char  *fmt = "%zu bytes from %s (%s): icmp_seq=%zu ttl=%zu time=%0.3f ms";
            printf(fmt, icmpmsg_size, fqdn ? fqdn : ip, ip, seqnum, ttl, rtt_time);
        }

        printf("%s\n", icmpresp->state.is_duplicate ? " (DUP!)" : "");
    }
}

void    put_ping_statistics(const pingctx_t *pctx) {
    assert(pctx);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_probe_time, TIMESPEC_ZERO) > 0);

    const char  *input_host = pctx->config.dest.input_host;
    printf("\n--- %s ping statistics ---\n", input_host);

    const size_t    sent = pctx->state.probes.sent;
    const size_t    received = pctx->state.probes.received;
    const size_t    duplicats = pctx->state.probes.duplicats;
    const double    packet_loss_prct = calc_packet_loss_percentage(pctx);

    const char  *fmt = "%u packets transmitted, %u received, %u duplicates, %g%% packet loss\n";
    printf(fmt, sent, received, duplicats, packet_loss_prct);

    if (pctx->state.probes.received) {
        const char  *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
        printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, calc_rtt_stddev(pctx->state.rtt.smean, pctx->state.rtt.avg, pctx->state.probes.received));
    }
}
