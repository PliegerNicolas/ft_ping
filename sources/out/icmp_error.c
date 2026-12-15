/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   icmp_error.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/22 10:31:08 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 01:09:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

static char *pick_icmp4_error_diagnostic_msg(const int type, const int code) {
    switch (type) {
        case ICMP_DEST_UNREACH:
            switch (code) {
                case ICMP_NET_UNREACH: return "Destination Net Unreachable";
                case ICMP_HOST_UNREACH: return "Destination Host Unreachable";
                case ICMP_PROT_UNREACH: return "Destination Protocol Unreachable";
                case ICMP_PORT_UNREACH: return "Destination Port Unreachable";
                case ICMP_FRAG_NEEDED: return "Fragmentation needed and DF set";
                case ICMP_SR_FAILED: return "Source Route Failed";
                case ICMP_NET_UNKNOWN: return "Network Unknown";
                case ICMP_HOST_UNKNOWN: return "Host Unknown";
                case ICMP_HOST_ISOLATED: return "Host Isolated";
                case ICMP_NET_UNR_TOS: return "Destination Network Unreachable At This TOS";
                case ICMP_HOST_UNR_TOS: return "Destination Host Unreachable At This TOS";
            #ifdef ICMP_PKT_FILTERED
                case ICMP_PKT_FILTERED: return "Packet Filtered";
            #endif
            #ifdef ICMP_PREC_VIOLATION
                case ICMP_PREC_VIOLATION: return "Precedence Violation";
            #endif
            #ifdef ICMP_PREC_CUTOFF
                case ICMP_PREC_CUTOFF: return "Precedence Cutoff";
            #endif
                default: return "Destination Unreachable";
            }
        case ICMP_TIME_EXCEEDED:
            switch (code) {
                case ICMP_EXC_TTL: return "Time to live exceeded";
                case ICMP_EXC_FRAGTIME: return "Frag reassembly time exceeded";
                default: return "Time Exceeded";
            }
        case ICMP_REDIRECT:
            switch (code) {
                case ICMP_REDIR_NET: return "Redirect Network";
                case ICMP_REDIR_HOST: return "Redirect Host";
                case ICMP_REDIR_NETTOS: return "Redirect Type of Service and Network";
                case ICMP_REDIR_HOSTTOS: return "Redirect Type of Service and Host";
                default: return "Redirect";
            }
        default:
            return "Unknown ICMP4 Error";
    }
}

static char *pick_icmp6_error_diagnostic_msg(const int type, const int code) {
    switch (type) {
        case ICMP6_DST_UNREACH:
            switch (code) {
                case ICMP6_DST_UNREACH_NOROUTE: return "No route to destination";
                case ICMP6_DST_UNREACH_ADMIN: return "Destination administratively prohibited";
                case ICMP6_DST_UNREACH_BEYONDSCOPE: return "Beyond scope of source address";
                case ICMP6_DST_UNREACH_ADDR: return "Address unreachable";
                case ICMP6_DST_UNREACH_NOPORT: return "Port unreachable";
                default: return "Destination Unreachable";
            }
        case ICMP6_PACKET_TOO_BIG:
            switch (code) {
                default: return "Packet Too Big";
            }
        case ICMP6_TIME_EXCEEDED:
            switch (code) {
                case ICMP6_TIME_EXCEED_TRANSIT: return "Hop limit exceeded";
                case ICMP6_TIME_EXCEED_REASSEMBLY: return "Fragment reassembly timeout";
                default: return "Time Exceeded";
            }
        case ICMP6_PARAM_PROB:
            switch (code) {
                case ICMP6_PARAMPROB_HEADER: return "Erroneous header field";
                case ICMP6_PARAMPROB_NEXTHEADER: return "Unrecognized Next Header type";
                case ICMP6_PARAMPROB_OPTION: return "Unrecognized IPv6 option";
                default: return "Parameter Problem";
            }
        default:
            return "Unknown ICMP6 Error";
    }
}

static void put_inline_title(const char *name, const unsigned int total_len, const bool last) {
    assert(name);

    const unsigned int  name_len = strlen(name);

    if (total_len < name_len)
        return;
    printf("%*s%s", total_len, name, last ? "\n" : " ");
}

/* * ============================== EXTERNAL ============================== * */

/* DIAGNOSTICS */

char    *pick_icmp_error_diagnostic_msg_by_type(const int ai_family, const int type, const int code) {
    if (ai_family == AF_INET)
        return pick_icmp4_error_diagnostic_msg(type, code);
    else if (ai_family == AF_INET6)
        return pick_icmp6_error_diagnostic_msg(type, code);
    return "Internal Error";
}

char    *pick_icmp_error_diagnostic_msg(const resp_t *resp) {
    ASSERT_RESPONSE(resp);

    if (!resp->ops.has_solicited_reply_type(resp))
        return "Internal Error";
    else if (resp->ops.has_echo_reply_type(resp))
        return "Internal Error";

    const icmpXhdr_t icmphdr = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length);

    // Should match the conditions set by `resp->ops.has_solicited_reply_type` excluding `resp->ops.has_echo_reply_type(resp)`.
    if (icmphdr.version == V4)
        return pick_icmp4_error_diagnostic_msg(icmphdr.type, icmphdr.code);
    else if (icmphdr.version == V6)
        return pick_icmp6_error_diagnostic_msg(icmphdr.type, icmphdr.code);
    return "Internal Error";
}

/* DUMP */

void    dump_icmp_error_src_iphdr(const resp_t *resp) {
    ASSERT_RESPONSE(resp);
    assert(resp->ops.has_solicited_reply_type(resp) && !resp->ops.has_echo_reply_type(resp));

    if (!resp->map.icmp.error_payload.src_iphdr)
        return;
    else if (resp->map.icmp.payload_end <= resp->map.icmp.error_payload.src_iphdr)
        return;

    const size_t    embedded_src_ip_packet_length = resp->map.icmp.payload_end - resp->map.icmp.error_payload.src_iphdr;
    const ipXhdr_t  src_iphdr = resp->ops.parse_iphdr(resp->map.icmp.error_payload.src_iphdr, embedded_src_ip_packet_length);

    char            src_ip_str[INET6_ADDRSTRLEN] = {0};
    char            dst_ip_str[INET6_ADDRSTRLEN] = {0};

    netaddr_to_ip(&src_iphdr.src, src_ip_str, sizeof(src_ip_str));
    netaddr_to_ip(&src_iphdr.dest, dst_ip_str, sizeof(dst_ip_str));

    printf("IP Hdr Dump:\n");
    putchar(' '); dump_buffer_as_hex(resp->map.icmp.error_payload.src_iphdr, src_iphdr.base_length + src_iphdr.options_length, 2);

    const struct {
        char    *name;
        int     length;
    } iphdr_dump_fields[] = {
        { "Vr",   2 },
        { "HL",   2 },
        { "TOS",  3 },
        { "Len",  3 },
        { "ID",   5 },
        { "Flg",  5 },
        { "Off",  4 },
        { "TTL",  3 },
        { "Pro",  3 },
        { "Cks",  3 },
        { "Src",  15 },
        { "Dst",  15 },
        // { "Data", 8 }, // Should include iphdr extended_options
    };

    for (size_t i = 0; i < sizeof(iphdr_dump_fields) / sizeof(iphdr_dump_fields[0]); ++i)
        put_inline_title(iphdr_dump_fields[i].name, iphdr_dump_fields[i].length, i == (sizeof(iphdr_dump_fields) / sizeof(iphdr_dump_fields[0]) - 1));

    printf("%*u ", iphdr_dump_fields[0].length, src_iphdr.version);
    printf("%*zu ", iphdr_dump_fields[1].length, (src_iphdr.base_length + src_iphdr.options_length) / 4);
    printf("%0*u ", iphdr_dump_fields[2].length, src_iphdr.type_of_service);
    printf("%0*zu ", iphdr_dump_fields[3].length, src_iphdr.base_length + src_iphdr.options_length + src_iphdr.payload_length); // Len ?
    printf("%0*u ", iphdr_dump_fields[4].length, src_iphdr.id); // Ident
    printf("%*u ", iphdr_dump_fields[5].length, src_iphdr.flags); // Flg ?
    printf("%0*u ", iphdr_dump_fields[6].length, src_iphdr.fragmentation_offset); // Off ?
    printf("%0*u ", iphdr_dump_fields[7].length, src_iphdr.hop_limit);
    printf("%0*u ", iphdr_dump_fields[8].length, src_iphdr.protocol);
    printf("%*u ", iphdr_dump_fields[9].length, ntohs(src_iphdr.checksum)); // Checksum
    printf("%*s ", iphdr_dump_fields[10].length, src_ip_str);
    printf("%*s ", iphdr_dump_fields[11].length, dst_ip_str);
    putchar('\n');
}

void    dump_icmp_error_src_icmphdr(const resp_t *resp) {
    ASSERT_RESPONSE(resp);
    assert(resp->ops.has_solicited_reply_type(resp) && !resp->ops.has_echo_reply_type(resp));

    if (!resp->map.icmp.error_payload.src_icmphdr)
        return;

    const size_t        embedded_src_icmp_message_length = resp->map.icmp.payload_end - resp->map.icmp.error_payload.src_icmphdr;
    const icmpXhdr_t    icmphdr = resp->ops.parse_icmphdr(resp->map.icmp.error_payload.src_icmphdr, embedded_src_icmp_message_length);

    const char  *fmt = "ICMP: type %u code %u size %zu id 0x%04x seqnum 0x%04x\n";
    printf(fmt, icmphdr.type, icmphdr.code, embedded_src_icmp_message_length, icmphdr.id, icmphdr.seqnum); // Check if correct length
}
