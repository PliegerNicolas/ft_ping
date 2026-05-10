/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dump.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/12 22:11:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/09 15:54:50 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    dump_uint8_array_as_hex(const uint8_t *array, const size_t array_len, const size_t group_size) {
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

// void    debug_scan_icmpmsg_buffer(const int ai_family, const uint8_t *icmpmsg_buffer, const size_t icmpmsg_buffer_len) {
//     assert(ai_family == AF_INET || ai_family == AF_INET6);
//     assert(icmpmsg_buffer && icmpmsg_buffer_len > ICMP_MIN_MESSAGE_SIZE && icmpmsg_buffer_len < ICMP_MAX_MESSAGE_SIZE);

//     switch (ai_family) {
//         case AF_INET:
//             const struct icmphdr *icmp4hdr = (const struct icmphdr *)icmpmsg_buffer;
//             printf("ICMPv4 Msg Scan:\n");
//             printf("Type: %u\n", icmp4hdr->type);
//             printf("Code: %u\n", icmp4hdr->code);
//             printf("Checksum: 0x%04x\n", ntohs(icmp4hdr->checksum));
//             printf("Identifier: 0x%04x\n", ntohs(icmp4hdr->un.echo.id));
//             printf("Sequence Number: 0x%04x\n", ntohs(icmp4hdr->un.echo.sequence));
//             break;
//         case AF_INET6:
//             const struct icmp6_hdr *icmp6hdr = (const struct icmp6_hdr *)icmpmsg_buffer;
//             printf("ICMPv6 Msg Scan:\n");
//             printf("Type: %u\n", icmp6hdr->icmp6_type);
//             printf("Code: %u\n", icmp6hdr->icmp6_code);
//             printf("Checksum: 0x%04x\n", ntohs(icmp6hdr->icmp6_cksum));
//             printf("Identifier: 0x%04x\n", ntohs(icmp6hdr->icmp6_id));
//             printf("Sequence Number: 0x%04x\n", ntohs(icmp6hdr->icmp6_seq));
//             break;
//         default:
//             errno = EAFNOSUPPORT;
//     }
// }
