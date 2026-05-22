/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/19 21:02:14 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/22 16:38:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

# include "ping.h"

/* * =============================== STATIC =============================== * */

/* Utils */

/** @return `uint8_t [0;255]` or `-1` if unavailable. */
static int  pick_response_ttl(const resp_t *resp) {
    ASSERT_RESPONSE(resp);
    
    if (!resp->ops.has_solicited_reply_type(resp))
        return -1;

    if (resp->ancillary_data.hop_limit)
        return (uint8_t)resp->ancillary_data.hop_limit;
    else if (resp->map.icmp.header) {
        const ipXhdr_t  iphdr = resp->ops.parse_iphdr(resp->map.ip.header, resp->ip_packet_length);
        return (uint8_t)iphdr.hop_limit;
    }

    return -1;
}

static double   calc_response_rtt_ms(const resp_t *resp) {
    ASSERT_RESPONSE(resp);
    assert(timespec_cmp(resp->timers.rcvd_time, TIMESPEC_ZERO) > 0);

    if (timespec_cmp(resp->timers.sent_time, TIMESPEC_ZERO) <= 0)
        return NAN;
    return timespec_to_ms(timespec_sub(resp->timers.rcvd_time, resp->timers.sent_time));
}

/* PUT PING RESPONSE */

static void put_ping_response_prefix(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_RESPONSE(resp);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (!resp->ops.has_solicited_reply_type(resp) != IS_SOLICITED)
        return;

    const char      *ip = pio->dest.ip;
    const char      *fqdn = *pio->dest.fqdn ? pio->dest.fqdn : NULL;
    const size_t    icmp_msg_len = resp->icmp_message_length;

    if (fqdn) {
        const char  *fmt = "%zu bytes from %s (%s): ";
        printf(fmt, icmp_msg_len, fqdn, ip);
    } else {
        const char  *fmt = "%zu bytes from %s: ";
        printf(fmt, icmp_msg_len, ip);
    }
}

static void put_ping_response_suffix(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp, const req_t *reference_req) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_RESPONSE(resp);
    ASSERT_REQUEST(reference_req);
    assert(resp->ops.is_well_formed(resp, reference_req) == IS_WELL_FORMED && resp->ops.is_solicited(resp, reference_req) != IS_UNSOLICITED);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (!resp->ops.has_solicited_reply_type(resp))
        return;

    const icmpXhdr_t    icmphdr = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length);

    const uint16_t      seqnum = icmphdr.seqnum;
    const int           ttl_or_error = pick_response_ttl(resp); // If validated, should be casted to (uint8_t).
    const double        response_rtt_ms = calc_response_rtt_ms(resp);
    const bool          is_duplicate = resp->ancillary_data.is_duplicate;

    if (resp->ops.has_echo_reply_type(resp)) {
        printf("icmp_seq=%u", seqnum);
        if (ttl_or_error >= 0)
            printf(" ttl=%u", (uint8_t)ttl_or_error);
        if (!is_nan(response_rtt_ms))
            printf(" time=%.3f ms", response_rtt_ms);
        printf("%s\n", is_duplicate? " (DUP!)" : "");
    } else {
        printf("%s\n", pick_icmp_error_diagnostic_msg(resp));
        if (pctx->config.mode_verbose) {
            dump_icmp_error_src_iphdr(resp);
            dump_icmp_error_src_icmphdr(resp);
        }
    }
}

/* * ============================== EXTERNAL ============================== * */

void    put_ping_initialization_message(const pingctx_t *pctx, const pingio_t *pio, const req_t *reference_req) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_REQUEST(reference_req);

    const char      *input_host = pio->dest.input_host;
    const char      *ip = pio->dest.ip;
    const uint16_t  ident = pctx->config.params.ident;

    if (pctx->config.mode_verbose) {
        const char  *fmt_verbose = "PING: %s (%s): %ld data bytes, id %#x = %d\n";
        printf(fmt_verbose, input_host, ip, reference_req->length, ident, ident);
    } else {
        const char  *fmt = "PING: %s (%s): %ld data bytes\n";
        printf(fmt, input_host, ip, reference_req->length);
    }
}

void    put_ping_request(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) <= 0)
        return;

    if (pctx->config.mode_flood) {
        putchar('.');
        return;
    }
}

void    put_ping_response(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp, const req_t *reference_req) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_RESPONSE(resp);
    ASSERT_REQUEST(reference_req);
    assert(resp->ops.is_well_formed(resp, reference_req) == IS_WELL_FORMED && resp->ops.is_solicited(resp, reference_req) != IS_UNSOLICITED);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (!resp->ops.has_solicited_reply_type(resp))
        return;

    if (pctx->config.mode_flood) {
        putchar('\b');
        return;
    }

    put_ping_response_prefix(pctx, pio, resp);
    put_ping_response_suffix(pctx, pio, resp, reference_req);
}

void    put_ping_statistics(const pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_PCTX(pctx);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);

    printf("\n--- %s ping statistics ---\n", pio->dest.input_host);

    {
        const char  *base_fmt = "%zu packets transmitted, %zu received";
        printf(base_fmt, pctx->state.probes.sent, pctx->state.probes.received);
        if (pctx->state.probes.duplicates > 0)
            printf(", %zu duplicates", pctx->state.probes.duplicates);
        if (pctx->state.probes.corruptions > 0)
            printf(", %zu corrupted", pctx->state.probes.corruptions);
        if (pctx->state.probes.icmp_errors > 0)
            printf(", %zu errors", pctx->state.probes.icmp_errors);
        const size_t    lost_packets = pctx->ops.get_lost_packets(pctx);
        const double    lost_packets_prct = lost_packets > 0 ? ((double)lost_packets / (double)pctx->state.probes.sent) * 100.0 : 0.0;
        printf(", %.2f%% packet loss\n", lost_packets_prct);
    }

    if (pctx->ops.response_supports_embedded_timespec(pctx) && pctx->state.probes.received > 0) {
        const char      *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
        const double    rtt_stddev = calc_rtt_stddev(pctx->state.rtt.smean, pctx->state.rtt.avg, pctx->state.probes.received);
        printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, rtt_stddev);
    }
}

// /* ************************************************************************** */
// /*                                                                            */
// /*                                                        :::      ::::::::   */
// /*   ping.c                                             :+:      :+:    :+:   */
// /*                                                    +:+ +:+         +:+     */
// /*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
// /*                                                +#+#+#+#+#+   +#+           */
// /*   Created: 2026/05/15 21:19:21 by nplieger          #+#    #+#             */
// /*   Updated: 2026/05/19 20:45:24 by nplieger         ###   ########.fr       */
// /*                                                                            */
// /* ************************************************************************** */

// #include "ping.h"

// /* * =============================== STATIC =============================== * */

// // /* ICMP RESULT */

// // static char *pick_icmp_error_diagnostic_msg(const pingio_t *pio, const resp_t *resp) {
// //     ASSERT_PIO(pio);
// //     ASSERT_PROCESSED_RESPONSE(resp);

// //     static struct icmp_code_descr {
// //         int     type;
// //         int     code;
// //         char    *diag;
// //     } const icmp_code_descr[] = {
// //         {ICMP_DEST_UNREACH, ICMP_NET_UNREACH, "Destination Net Unreachable"},
// //         {ICMP_DEST_UNREACH, ICMP_HOST_UNREACH, "Destination Host Unreachable"},
// //         {ICMP_DEST_UNREACH, ICMP_PROT_UNREACH, "Destination Protocol Unreachable"},
// //         {ICMP_DEST_UNREACH, ICMP_PORT_UNREACH, "Destination Port Unreachable"},
// //         {ICMP_DEST_UNREACH, ICMP_FRAG_NEEDED, "Fragmentation needed and DF set"},
// //         {ICMP_DEST_UNREACH, ICMP_SR_FAILED, "Source Route Failed"},
// //         {ICMP_DEST_UNREACH, ICMP_NET_UNKNOWN, "Network Unknown"},
// //         {ICMP_DEST_UNREACH, ICMP_HOST_UNKNOWN, "Host Unknown"},
// //         {ICMP_DEST_UNREACH, ICMP_HOST_ISOLATED, "Host Isolated"},
// //         {ICMP_DEST_UNREACH, ICMP_NET_UNR_TOS, "Destination Network Unreachable At This TOS"},
// //         {ICMP_DEST_UNREACH, ICMP_HOST_UNR_TOS, "Destination Host Unreachable At This TOS"},
// //         {ICMP_REDIRECT, ICMP_REDIR_NET, "Redirect Network"},
// //         {ICMP_REDIRECT, ICMP_REDIR_HOST, "Redirect Host"},
// //         {ICMP_REDIRECT, ICMP_REDIR_NETTOS, "Redirect Type of Service and Network"},
// //         {ICMP_REDIRECT, ICMP_REDIR_HOSTTOS, "Redirect Type of Service and Host"},
// //         {ICMP_TIME_EXCEEDED, ICMP_EXC_TTL, "Time to live exceeded"},
// //         {ICMP_TIME_EXCEEDED, ICMP_EXC_FRAGTIME, "Frag reassembly time exceeded"},
// //     #ifdef ICMP_PKT_FILTERED
// //         {ICMP_DEST_UNREACH, ICMP_PKT_FILTERED, "Packet Filtered"},
// //     #endif
// //     #ifdef ICMP_PREC_VIOLATION
// //         {ICMP_DEST_UNREACH, ICMP_PREC_VIOLATION, "Precedence Violation"},
// //     #endif
// //     #ifdef ICMP_PREC_CUTOFF
// //         {ICMP_DEST_UNREACH, ICMP_PREC_CUTOFF, "Precedence Cutoff"},
// //     #endif
// //     };

// //     uint8_t type;
// //     uint8_t code;

// //     switch (pio->socket->ai_family) {
// //         case AF_INET:
// //             const struct icmphdr    *icmp4hdr = (const struct icmphdr *)resp->map.ip.header;
// //             type = icmp4hdr->type;
// //             code = icmp4hdr->code;
// //             break;
// //         case AF_INET6:
// //             const struct icmp6_hdr    *icmp6hdr = (const struct icmp6_hdr *)resp->map.ip.header;
// //             type = icmp6hdr->icmp6_type;
// //             code = icmp6hdr->icmp6_code;
// //             break;
// //         default:
// //             return "Unknown ICMP error";
// //     }

// //     for(size_t i = 0; i < sizeof(icmp_code_descr) / sizeof(icmp_code_descr[0]); ++i)
// //         if (icmp_code_descr[i].type == type && icmp_code_descr[i].code == code)
// //             return icmp_code_descr[i].diag;
// //     return "Unknown ICMP error";
// // }

// // static void put_ping_icmp_result_prefix(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_PIO(pio);
// //     ASSERT_PROCESSED_RESPONSE(resp);
// //     assert(resp->state.is_well_formed && resp->state.is_solicited);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
// //     assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

// //     const char  *ip = pio->dest.ip;
// //     const char  *fqdn = (*pio->dest.fqdn) ? pio->dest.fqdn : NULL;

// //     if (pctx->config.mode_verbose && fqdn)
// //         printf("%zu bytes from %s (%s): ", resp->icmp_message_length, fqdn, ip);
// //     else
// //         printf("%zu bytes from %s: ", resp->icmp_message_length, ip);
// // }

// // static void put_ping_icmp_result_suffix(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_PIO(pio);
// //     ASSERT_PROCESSED_RESPONSE(resp);
// //     assert(resp->state.is_well_formed && resp->state.is_solicited);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
// //     assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

// //     if (resp->ops.is_echo_reply(resp)) {
// //         const char  *fmt = "icmp_seq=%u ttl=%u time=%.3f ms";
// //         printf(fmt, 0, 0, 0.0); // TODO
// //         printf("%s\n", resp->state.is_duplicate ? " (DUP!)" : "");
// //     } else {
// //         printf("%s\n", pick_icmp_error_diagnostic_msg(pio, resp));
// //         if (pctx->config.mode_verbose) {
// //             // DUMP IP_HDR
// //             // DUMP ICMP_HDR
// //         }
// //     }

// // };

// // /* * ============================== EXTERNAL ============================== * */

// // void    put_ping_response(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_PIO(pio);
// //     ASSERT_PROCESSED_RESPONSE(resp);
// //     assert(resp->state.is_well_formed && resp->state.is_solicited);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
// //     assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

// //     if (pctx->config.mode_flood) {
// //         putchar('\b');
// //         return;
// //     }

// //     put_ping_icmp_result_prefix(pctx, pio, resp);
// //     put_ping_icmp_result_suffix(pctx, pio, resp);
// // };

// // void    put_ping_statistics(const pingctx_t *pctx, const pingio_t *pio) {
// //     ASSERT_PCTX(pctx);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);

// //     printf("\n--- %s ping statistics ---\n", pio->dest.input_host);

// //     {
// //         printf("%zu packets transmitted, %zu received", pctx->state.probes.sent, pctx->state.probes.received);
// //         if (pctx->state.probes.duplicates > 0)
// //             printf(", %zu duplicates", pctx->state.probes.duplicates);
// //         if (pctx->state.probes.corruptions > 0)
// //             printf(", %zu corrupted", pctx->state.probes.corruptions);
// //         if (pctx->state.probes.errors > 0)
// //             printf(", %zu errors", pctx->state.probes.errors);
// //         const double packet_loss_prct = calc_packet_loss_percentage(pctx);
// //         printf(", %.2f%% packet loss\n", packet_loss_prct);
// //     }
// //     // const char  *fmt = ""

// //     // const char  *fmt = "%u packets transmitted, %u received, %g%% packet loss\n";
// //     // printf(fmt);

// //     if (response_can_embed_sent_timespec(pctx) && pctx->state.probes.received > 0) {
// //         const char      *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
// //         const double    rtt_stddev = calc_rtt_stddev(pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.probes.received);
// //         printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, rtt_stddev);
// //     }
// // };

// // /* ************************************************************************** */
// // /*                                                                            */
// // /*                                                        :::      ::::::::   */
// // /*   ping.c                                             :+:      :+:    :+:   */
// // /*                                                    +:+ +:+         +:+     */
// // /*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
// // /*                                                +#+#+#+#+#+   +#+           */
// // /*   Created: 2026/05/11 10:19:48 by nplieger          #+#    #+#             */
// // /*   Updated: 2026/05/15 16:54:50 by nplieger         ###   ########.fr       */
// // /*                                                                            */
// // /* ************************************************************************** */

// // #include "ping.h"

// // static struct icmp_code_descr {
// //     int     type;
// //     int     code;
// //     char    *diag;
// // } icmp_code_descr[] = {
// //     {ICMP_DEST_UNREACH, ICMP_NET_UNREACH, "Destination Net Unreachable"},
// //     {ICMP_DEST_UNREACH, ICMP_HOST_UNREACH, "Destination Host Unreachable"},
// //     {ICMP_DEST_UNREACH, ICMP_PROT_UNREACH, "Destination Protocol Unreachable"},
// //     {ICMP_DEST_UNREACH, ICMP_PORT_UNREACH, "Destination Port Unreachable"},
// //     {ICMP_DEST_UNREACH, ICMP_FRAG_NEEDED, "Fragmentation needed and DF set"},
// //     {ICMP_DEST_UNREACH, ICMP_SR_FAILED, "Source Route Failed"},
// //     {ICMP_DEST_UNREACH, ICMP_NET_UNKNOWN, "Network Unknown"},
// //     {ICMP_DEST_UNREACH, ICMP_HOST_UNKNOWN, "Host Unknown"},
// //     {ICMP_DEST_UNREACH, ICMP_HOST_ISOLATED, "Host Isolated"},
// //     {ICMP_DEST_UNREACH, ICMP_NET_UNR_TOS, "Destination Network Unreachable At This TOS"},
// //     {ICMP_DEST_UNREACH, ICMP_HOST_UNR_TOS, "Destination Host Unreachable At This TOS"},
// //     {ICMP_REDIRECT, ICMP_REDIR_NET, "Redirect Network"},
// //     {ICMP_REDIRECT, ICMP_REDIR_HOST, "Redirect Host"},
// //     {ICMP_REDIRECT, ICMP_REDIR_NETTOS, "Redirect Type of Service and Network"},
// //     {ICMP_REDIRECT, ICMP_REDIR_HOSTTOS, "Redirect Type of Service and Host"},
// //     {ICMP_TIME_EXCEEDED, ICMP_EXC_TTL, "Time to live exceeded"},
// //     {ICMP_TIME_EXCEEDED, ICMP_EXC_FRAGTIME, "Frag reassembly time exceeded"},
// // #ifdef ICMP_PKT_FILTERED
// //     {ICMP_DEST_UNREACH, ICMP_PKT_FILTERED, "Packet Filtered"},
// // #endif
// // #ifdef ICMP_PREC_VIOLATION
// //     {ICMP_DEST_UNREACH, ICMP_PREC_VIOLATION, "Precedence Violation"},
// // #endif
// // #ifdef ICMP_PREC_CUTOFF
// //     {ICMP_DEST_UNREACH, ICMP_PREC_CUTOFF, "Precedence Cutoff"},
// // #endif
// // };

// // /* * =============================== STATIC =============================== * */

// // static void append_icmp_result(const pingctx_t *pctx, const icmpresp_t *resp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_ICMPRESP(resp);

// //     // IP/ICMP header
// //     const uint16_t  seqnum = extract_icmp_seqnum_from_icmpresp(pctx, resp);
// //     const uint8_t   ttl = resp->netinfo.hop_limit;

// //     if (supports_rcvd_timestamps(pctx)) {
// //         const char      *fmt = "icmp_seq=%u ttl=%u time=%0.3f ms";
// //         const double    rtt_time = timespec_to_ms(timespec_sub(resp->timers.rcvd_time, resp->timers.sent_time));
// //         printf(fmt, seqnum, ttl, rtt_time);
// //     } else {
// //         const char  *fmt = "icmp_seq=%u ttl=%u";
// //         printf(fmt, seqnum, ttl);
// //     }

// //     printf ("%s\n", resp->state.is_duplicate ? " (DUP!)" : "");
// // };

// // static void append_icmp_error_diagnostic(const pingctx_t *pctx, const icmpresp_t *resp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_ICMPRESP(resp);

// //     const uint8_t   icmp_type = extract_icmp_type_from_icmpresp(pctx, resp);
// //     const uint8_t   icmp_code = extract_icmp_code_from_icmpresp(pctx, resp);
// //     const char      *diag_msg = NULL;

// //     const size_t    diagnostic_cases = sizeof(icmp_code_descr) / sizeof(icmp_code_descr[0]);
// //     for (size_t i = 0; i < diagnostic_cases; i++) {
// //         if (icmp_code_descr[i].type == icmp_type && icmp_code_descr[i].code == icmp_code) {
// //             diag_msg = icmp_code_descr[i].diag;
// //             break;
// //         }
// //     }

// //     const char  *fmt = "%s (type: %u, code: %u)\n";
// //     printf(fmt, diag_msg ? diag_msg : "Unknown ICMP type/code", icmp_type, icmp_code);
// // };

// // /* * ============================== EXTERNAL ============================== * */

// // void    put_ping_initialization(const pingctx_t *pctx, const icmpmsg_t *ref_icmpmsg) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_ICMPMSG(ref_icmpmsg);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) == 0); // Should be set just after.
// //     assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) == 0);

// //     // Target
// //     const char      *input_host = pctx->state.host_info.input_host;
// //     const char      *ip = pctx->state.host_info.ip;

// //     // Probe sizes
// //     const size_t    icmp_packet_size = ref_icmpmsg->length + infer_min_iphdr_size(pctx->config.socket->ai_family);
// //     const size_t    icmp_message_size = ref_icmpmsg->length;
// //     const size_t    icmp_payload_size = icmp_message_size - infer_icmphdr_size(pctx->config.socket->ai_family);

// //     // IP/ICMP header
// //     const uint16_t  ident = pctx->config.params.ident;

// //     if (pctx->config.mode_verbose) {
// //         const char  *fmt = "PING: %s (%s): %ld(%ld) data bytes, id %#x = %d\n";
// //         printf(fmt, input_host, ip, icmp_packet_size, icmp_payload_size, ident, ident);
// //     } else {
// //         const char  *fmt = "PING: %s (%s): %ld(%ld) data bytes\n";
// //         printf(fmt, input_host, ip, icmp_packet_size, icmp_payload_size);
// //     }
// // };

// // void    put_ping_sent_probe(const pingctx_t *pctx, const icmpmsg_t *msg) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_ICMPMSG(msg);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
// //     assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

// //     if (pctx->config.mode_flood)
// //         putchar('.');
// // };

// // void    put_ping_response(const pingctx_t *pctx, const iphdr_t *resp_iphdr, const icmpresp_t *resp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_IPHDR(resp_iphdr);
// //     ASSERT_ICMPRESP(resp);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
// //     assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

// //     if (!resp->state.is_well_formed || !resp->state.is_authentic)
// //         return;

// //     if (pctx->config.mode_flood) {
// //         putchar('\b');
// //         return;
// //     }
    
// //     const size_t    icmp_message_size = resp->length;
// //     const char      *ip = pctx->state.host_info.ip;
// //     const char      *fqdn = *pctx->state.host_info.fqdn ? pctx->state.host_info.fqdn : NULL;

// //     if (pctx->config.mode_verbose && fqdn)
// //         printf("%zu bytes from %s (%s): ", icmp_message_size, fqdn, ip);
// //     else
// //         printf("%zu bytes from %s: ", icmp_message_size, ip);

// //     if (is_echo_reply(pctx, resp)) {
// //         append_icmp_result(pctx, resp);
// //     } else {
// //         append_icmp_error_diagnostic(pctx, resp);
// //         // dump_icmphdr(pctx, &icmphdr);
// //     }
// // };

// // void    put_ping_statistics(const pingctx_t *pctx) {
// //     ASSERT_PCTX(pctx);
// //     assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);

// //     const char  *input_host = pctx->state.host_info.input_host;
// //     printf("\n--- %s ping statistics ---\n", input_host);

// //     const size_t    sent = pctx->state.probes.sent;
// //     const size_t    received = pctx->state.probes.received;
// //     const size_t    duplicats = pctx->state.probes.duplicats;
// //     const double    packet_loss_prct = calc_packet_loss_percentage(pctx);

// //     if (pctx->state.probes.duplicats > 0) {
// //         const char  *fmt = "%u packets transmitted, %u received, %u duplicates, %g%% packet loss\n";
// //         printf(fmt, sent, received, duplicats, packet_loss_prct);
// //     } else {
// //         const char  *fmt = "%u packets transmitted, %u received, %g%% packet loss\n";
// //         printf(fmt, sent, received, packet_loss_prct);
// //     }

// //     if (supports_rcvd_timestamps(pctx) && pctx->state.probes.received > 0) {
// //         const char      *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
// //         const double    rtt_stddev = calc_rtt_stddev(pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.probes.received);
// //         printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, rtt_stddev);
// //     }
// // };
