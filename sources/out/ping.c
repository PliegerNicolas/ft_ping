/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/19 21:02:14 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 01:09:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* Utils */

/** @return `uint8_t [0;255]` or `-1` if unavailable. */
static int  pick_response_ttl(const resp_t *resp) {
    ASSERT_RESPONSE(resp);
    
    if (!resp->ops.has_solicited_reply_type(resp))
        return -1;

    if (resp->ancillary_data.hop_limit)
        return (uint8_t)resp->ancillary_data.hop_limit;
    else if (resp->map.icmp.header && resp->map.ip.header) {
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

/** Reverse lookups are slow: the destination's name was resolved at startup, and the last other sender's is cached. */
static void put_sender(const pingctx_t *pctx, const pingio_t *pio, const netaddr_t *sender) {
    static netaddr_t    cached_sender;
    static char         cached_fqdn[NI_MAXHOST];
    char                ip[INET6_ADDRSTRLEN] = "?";
    const char          *fqdn = NULL;

    netaddr_to_ip(sender, ip, sizeof(ip));
    if (!pctx->config->rtf_numeric) {
        if (is_same_ip(sender, pio->dest.addr)) {
            fqdn = pio->dest.fqdn;
        } else {
            if (!is_same_ip(sender, &cached_sender)) {
                cached_sender = *sender;
                resolve_fqdn(&sender->sockaddr, sender->sockaddr_len, cached_fqdn, sizeof(cached_fqdn));
            }
            fqdn = cached_fqdn;
        }
    }

    if (fqdn && *fqdn)
        printf("%s (%s)", fqdn, ip);
    else
        printf("%s", ip);
}

/* PUT PING RESPONSE */

static void put_ping_response_prefix(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp) {
    ASSERT_PCTX(pctx);
    ASSERT_RESPONSE(resp);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (!resp->ops.has_solicited_reply_type(resp))
        return;

    const netaddr_t *sender = resp->sender.sockaddr_len > 0 ? &resp->sender : pio->dest.addr;

    printf("%zu bytes from ", resp->icmp_message_length);
    put_sender(pctx, pio, sender);
    printf(": ");
}

static void put_ping_response_suffix(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp, const req_t *reference_req) {
    ASSERT_PCTX(pctx);
    (void)pctx;
    ASSERT_PIO(pio);
    (void)pio;
    ASSERT_RESPONSE(resp);
    ASSERT_REQUEST(reference_req);
    (void)reference_req;
    assert(resp->ops.is_well_formed(resp, reference_req) == IS_WELL_FORMED && resp->ops.is_solicited(resp, reference_req, pio) != IS_UNSOLICITED);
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
        const int   ai_family = icmphdr.version == V6 ? AF_INET6 : AF_INET;
        put_icmp_error_diagnostic_msg(ai_family, icmphdr.type, icmphdr.code, resp->map.icmp.header[4]);
        if (pctx->config->rtf_verbose) {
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
    const uint16_t  ident = pctx->ident;
    const ptrdiff_t icmp_payload_size = reference_req->map.icmp.payload_end && reference_req->map.icmp.payload_start ? reference_req->map.icmp.payload_end - reference_req->map.icmp.payload_start : 0;

    if (pctx->config->rtf_verbose) {
        const char  *fmt_verbose = "PING %s (%s): %ld data bytes, id %#x = %d\n";
        printf(fmt_verbose, input_host, ip, icmp_payload_size, ident, ident);
    } else {
        const char  *fmt = "PING %s (%s): %ld data bytes\n";
        printf(fmt, input_host, ip, icmp_payload_size);
    }
}

void    put_ping_request(const pingctx_t *pctx) {
    ASSERT_PCTX(pctx);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) <= 0)
        return;

    if (pctx->config->rtf_flood) {
        putchar('.');
        fflush(stdout);
        return;
    }
}

void    put_ping_response(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp, const req_t *reference_req) {
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);
    ASSERT_RESPONSE(resp);
    ASSERT_REQUEST(reference_req);
    assert(resp->ops.is_well_formed(resp, reference_req) == IS_WELL_FORMED && resp->ops.is_solicited(resp, reference_req, pio) != IS_UNSOLICITED);
    assert(timespec_cmp(pctx->state.timers.start_time, TIMESPEC_ZERO) > 0);
    assert(timespec_cmp(pctx->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (!resp->ops.has_solicited_reply_type(resp))
        return;

    if (pctx->config->rtf_flood) {
        putchar('\b');
        fflush(stdout);
        return;
    }

    put_ping_response_prefix(pctx, pio, resp);
    put_ping_response_suffix(pctx, pio, resp, reference_req);
}

void    put_ping_queued_icmp_error(const pingctx_t *pctx, const pingio_t *pio, const struct sock_extended_err *ee, const uint8_t *quoted_icmp_msg, const size_t quoted_icmp_msg_length) {
    ASSERT_PCTX(pctx);
    assert(ee);
    assert(quoted_icmp_msg);

    if (pctx->config->rtf_flood)
        return;

    const struct sockaddr   *offender = SO_EE_OFFENDER(ee);
    const int               ai_family = ee->ee_origin == SO_EE_ORIGIN_ICMP6 ? AF_INET6 : AF_INET;
    netaddr_t               sender = {0};
    size_t                  icmp_msg_length;

    // The ICMP error quotes the original IP header, then our ICMP message.
    if (ai_family == AF_INET)
        icmp_msg_length = ICMP4_HEADER_SIZE + IP4_HEADER_SIZE + quoted_icmp_msg_length;
    else
        icmp_msg_length = ICMP6_HEADER_SIZE + IP6_HEADER_SIZE + quoted_icmp_msg_length;

    if (offender->sa_family == AF_INET)
        sender.sockaddr_len = sizeof(struct sockaddr_in);
    else if (offender->sa_family == AF_INET6)
        sender.sockaddr_len = sizeof(struct sockaddr_in6);
    memcpy(&sender.sockaddr, offender, sender.sockaddr_len);

    printf("%zu bytes from ", icmp_msg_length);
    put_sender(pctx, pio, sender.sockaddr_len > 0 ? &sender : pio->dest.addr);
    printf(": ");
    put_icmp_error_diagnostic_msg(ai_family, ee->ee_type, ee->ee_code, ee->ee_info);

    // The queue only holds our ICMP message (same id/seq layout in ICMP and ICMPv6).
    if (pctx->config->rtf_verbose && quoted_icmp_msg_length >= sizeof(struct icmphdr)) {
        struct icmphdr  quoted_icmphdr;
        memcpy(&quoted_icmphdr, quoted_icmp_msg, sizeof(quoted_icmphdr));

        const char  *fmt = "ICMP: type %u, code %u, size %zu, id 0x%04x, seq 0x%04x\n";
        printf(fmt, quoted_icmphdr.type, quoted_icmphdr.code, quoted_icmp_msg_length, ntohs(quoted_icmphdr.un.echo.id), ntohs(quoted_icmphdr.un.echo.sequence));
    }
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
        printf(", %g%% packet loss\n", lost_packets_prct);
    }

    if (pctx->state.rtt.samples > 0) {
        const char      *fmt = "round-trip min/avg/max/stddev = %0.3f/%0.3f/%0.3f/%0.3f ms\n";
        const double    rtt_stddev = calc_rtt_stddev(pctx->state.rtt.smean, pctx->state.rtt.avg, pctx->state.rtt.samples);
        printf(fmt, pctx->state.rtt.min, pctx->state.rtt.avg, pctx->state.rtt.max, rtt_stddev);
    }
}
