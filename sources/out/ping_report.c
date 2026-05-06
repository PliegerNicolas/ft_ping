/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_report.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/12 22:33:30 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/06 11:14:52 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    put_ping_init_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
    // assert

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
    // assert

    if (pctx->config.mode_flood)
        putchar('.');
}

void    put_ping_response_line(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    // assert

    if (!icmpresp->state.is_valid)
        return;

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
            const char  *fmt = "%zu bytes from %s: icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
            printf(fmt, icmpmsg_size, ip, seqnum, ttl, rtt_time);
        } else {
            const char  *fmt = "%zu bytes from %s (%s): icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
            printf(fmt, icmpmsg_size, fqdn ? fqdn : ip, ip, seqnum, ttl, rtt_time);
        }
    }
}

void    put_ping_statistics(const pingctx_t *pctx) {
    // assert
    (void)pctx;
    printf("statistics zoum\n");
}

// void    put_ping_send_line(const pingctx_t *pctx) {
//     assert(pctx);

//     if (pctx->config.mode_flood)
//         putchar('.');
// }

// void    put_ping_reply_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
//     assert(pctx && pctx->state.probes.sent > 0);
//     assert(timespec_cmp(pctx->state.timers.last_received_probe_time, TIMESPEC_ZERO) > 0);

//     const size_t    icmp_msg_size = pctx->config.params.icmp_payload_size + icmpmsg->header_len;
//     const size_t    icmpseq = pctx->state.probes.sent - 1; // Because `pctx->probes.sent` has already been incremented by the caller.
//     const double    rtt_time = timespec_to_ms(timespec_sub(pctx->state.timers.last_received_probe_time, pctx->state.timers.last_sent_probe_time));

//     // Handle dup " (DUP    !)"

//     if (pctx->config.mode_flood)
//         putchar('\b');
//     else if (pctx->config.mode_numeric) {
//         const char *fmt = "%zu bytes from %s: icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
//         printf(fmt, icmp_msg_size, pctx->state.host_info.ip, icmpseq, pctx->state.rtt.last_received, rtt_time);
//     } else {
//         const char *fmt = "%zu bytes from %s (%s): icmp_seq=%zu ttl=%zu time=%0.3f ms\n";
//         printf(fmt, icmp_msg_size, pctx->state.host_info.fqdn, pctx->state.host_info.ip, icmpseq, pctx->state.rtt.last_received, rtt_time);
//     }
// }

// void    put_ping_statistics(const pingctx_t *pctx) {
//     assert(pctx);

//     printf("\n--- %s ping statistics ---\n", pctx->config.dest.input_host);

//     const double packet_loss_percentage = (pctx->state.probes.sent > 0)
//         ? ((double)(pctx->state.probes.sent - pctx->state.probes.received) * 100.0) / (double)pctx->state.probes.sent
//         : 0.0;

//     if (pctx->state.probes.duplicats > 0) {
//         const char *fmt = "%u packets transmitted, %u received, %u duplicates, %g%% packet loss\n";
//         printf(fmt, pctx->state.probes.sent, pctx->state.probes.received, pctx->state.probes.duplicats, packet_loss_percentage);
//     } else {
//         const char *fmt = "%u packets transmitted, %u received, %g%% packet loss\n";
//         printf(fmt, pctx->state.probes.sent, pctx->state.probes.received, packet_loss_percentage);
//     }

//     if (pctx->state.probes.received > 0) {
//         const char *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
//         const double rtt_stddev = calc_rtt_stddev(pctx->state.rtt.smean, pctx->state.rtt.avg, pctx->state.probes.received);
//         printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, rtt_stddev);
//     }
// }