/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dump.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/12 22:11:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/02 15:04:45 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    debug_dump_uint8_array_as_hex(const uint8_t *array, const size_t array_len, const size_t group_size) {
    assert(array);

    if (!array || array_len == 0)
        return;

    for (size_t i = 0; i < array_len; i++) {
        printf("%02x", array[i]);
        if (group_size && (i + 1) % group_size == 0 && (i + 1) < array_len)
            printf(" ");
    }
    printf("\n");
}

void    debug_scan_icmpmsg_buffer(const int ai_family, const uint8_t *icmpmsg_buffer, const size_t icmpmsg_buffer_len) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);
    assert(icmpmsg_buffer && icmpmsg_buffer_len > ICMP_MIN_MESSAGE_SIZE && icmpmsg_buffer_len < ICMP_MAX_MESSAGE_SIZE);

    switch (ai_family) {
        case AF_INET:
            const struct icmphdr *icmp4hdr = (const struct icmphdr *)icmpmsg_buffer;
            printf("ICMPv4 Msg Scan:\n");
            printf("Type: %u\n", icmp4hdr->type);
            printf("Code: %u\n", icmp4hdr->code);
            printf("Checksum: 0x%04x\n", ntohs(icmp4hdr->checksum));
            printf("Identifier: 0x%04x\n", ntohs(icmp4hdr->un.echo.id));
            printf("Sequence Number: 0x%04x\n", ntohs(icmp4hdr->un.echo.sequence));
            break;
        case AF_INET6:
            const struct icmp6_hdr *icmp6hdr = (const struct icmp6_hdr *)icmpmsg_buffer;
            printf("ICMPv6 Msg Scan:\n");
            printf("Type: %u\n", icmp6hdr->icmp6_type);
            printf("Code: %u\n", icmp6hdr->icmp6_code);
            printf("Checksum: 0x%04x\n", ntohs(icmp6hdr->icmp6_cksum));
            printf("Identifier: 0x%04x\n", ntohs(icmp6hdr->icmp6_id));
            printf("Sequence Number: 0x%04x\n", ntohs(icmp6hdr->icmp6_seq));
            break;
        default:
            errno = EAFNOSUPPORT;
    }
}

    // // Debug: Dump ICMP message bytes
    // printf("==============================\n");
    // fprintf(stderr, "ICMP MSG (%zu bytes): ", icmp_msg_len);
    // for (size_t dbg_i = 0; dbg_i < icmp_msg_len; ++dbg_i)
    //     fprintf(stderr, "%02x ", icmp_msg[dbg_i]);
    // fprintf(stderr, "\n");

// void    dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size) {
//     assert(buffer);

//     if (!buffer || buffer_len == 0)
//         return;

//     for (size_t i = 0; i < buffer_len; i++) {
//         printf("%02x", buffer[i]);
//         if (group_size && (i + 1) % group_size == 0 && (i + 1) < buffer_len)
//             printf(" ");
//     }
//     printf("\n");
// }

// void    iphdr_dump(const uint8_t *iphdr_buffer, const size_t iphdr_buffer_len) {
//     assert(iphdr_buffer);
//     assert(iphdr_buffer_len >= IP_MIN_HEADER_SIZE && iphdr_buffer_len <= IP_MAX_HEADER_SIZE);

//     char    hex_buffer[IP_MAX_HEADER_SIZE * 2 + 1] = {0};
//     bytearray_to_hexstr(iphdr_buffer, iphdr_buffer_len, hex_buffer, sizeof(hex_buffer));

//     // IP Hdr Dump:
//     //  4500 0054 127f 4000 3f01 b1dd ac13 0002 3625 9512 
//     // Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src	Dst	Data
//     //  4  5  00 0054 127f   2 0000  3f  01 b1dd 172.19.0.2  54.37.149.18 

//     // In hex each byte is represented by 2 chars.

//     printf("IP Hdr Dump:\n");
//     print_chunked(hex_buffer, sizeof(hex_buffer) - 1, 4);
//     printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src	Dst	Data\n");
//     printf(" ")
//     // printf(" 4500 0054 1482 4000 3f01 afda ac13 0002 3625 9512\n");   
//     // printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src	Dst	Data\n");
//     // printf(" 4  5  00 0054 1482   2 0000  3f  01 afda 172.19.0.2  54.37.149.18\n");
// }