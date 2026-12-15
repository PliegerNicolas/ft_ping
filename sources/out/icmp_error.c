/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   icmp_error.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/22 10:31:08 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 04:08:00 by nplieger         ###   ########.fr       */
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
        case ICMP_SOURCE_QUENCH:
            return "Source Quench";
        case ICMP_PARAMETERPROB:
            return "Parameter problem";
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

/** @return The IPv4 header's own total length: routers often quote only part of the packet. */
static size_t   get_ip_total_length(const uint8_t *iphdr, const ipXhdr_t *parsed_iphdr) {
    if (parsed_iphdr->version != V4)
        return parsed_iphdr->base_length + parsed_iphdr->options_length + parsed_iphdr->payload_length;

    uint16_t    tot_len;
    memcpy(&tot_len, iphdr + offsetof(struct iphdr, tot_len), sizeof(tot_len));
    return ntohs(tot_len);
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

void    put_icmp_error_diagnostic_msg(const int ai_family, const int type, const int code, const uint32_t info) {
    printf("%s", pick_icmp_error_diagnostic_msg_by_type(ai_family, type, code));
    if (ai_family == AF_INET && type == ICMP_PARAMETERPROB)
        printf(": pointer = %u", info);
    putchar('\n');
}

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

    const uint8_t   *options = resp->map.icmp.error_payload.src_iphdr + src_iphdr.base_length;

    printf("IP Hdr Dump:\n ");
    dump_buffer_as_hex(resp->map.icmp.error_payload.src_iphdr, src_iphdr.base_length, 2);
    printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src\tDst\tData\n");
    printf(" %1x  %1zx  %02x", src_iphdr.version, (src_iphdr.base_length + src_iphdr.options_length) / 4, src_iphdr.type_of_service);
    printf(" %04zx %04x", get_ip_total_length(resp->map.icmp.error_payload.src_iphdr, &src_iphdr), src_iphdr.id);
    printf("   %1x %04x", src_iphdr.flags, src_iphdr.fragmentation_offset);
    printf("  %02x  %02x %04x", src_iphdr.hop_limit, src_iphdr.protocol, ntohs(src_iphdr.checksum));
    printf(" %s ", src_ip_str);
    printf(" %s ", dst_ip_str);
    for (size_t i = 0; i < src_iphdr.options_length; ++i)
        printf("%02x", options[i]);
    putchar('\n');
}

void    dump_icmp_error_src_icmphdr(const resp_t *resp) {
    ASSERT_RESPONSE(resp);
    assert(resp->ops.has_solicited_reply_type(resp) && !resp->ops.has_echo_reply_type(resp));

    if (!resp->map.icmp.error_payload.src_icmphdr)
        return;

    const size_t        embedded_src_icmp_message_length = resp->map.icmp.payload_end - resp->map.icmp.error_payload.src_icmphdr;
    const icmpXhdr_t    icmphdr = resp->ops.parse_icmphdr(resp->map.icmp.error_payload.src_icmphdr, embedded_src_icmp_message_length);

    const char  *fmt = "ICMP: type %u, code %u, size %zu, id 0x%04x, seq 0x%04x\n";
    printf(fmt, icmphdr.type, icmphdr.code, embedded_src_icmp_message_length, icmphdr.id, icmphdr.seqnum); // Check if correct length
}
