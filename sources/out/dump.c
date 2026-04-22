/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dump.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/12 22:11:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/12 22:33:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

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