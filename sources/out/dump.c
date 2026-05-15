// /* ************************************************************************** */
// /*                                                                            */
// /*                                                        :::      ::::::::   */
// /*   dump.c                                             :+:      :+:    :+:   */
// /*                                                    +:+ +:+         +:+     */
// /*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
// /*                                                +#+#+#+#+#+   +#+           */
// /*   Created: 2026/05/12 10:43:13 by nplieger          #+#    #+#             */
// /*   Updated: 2026/05/15 16:53:57 by nplieger         ###   ########.fr       */
// /*                                                                            */
// /* ************************************************************************** */

// #include "ping.h"

// /* * =============================== STATIC =============================== * */

// static void dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size) {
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

// /* * ============================== EXTERNAL ============================== * */

// void    dump_iphdr(const pingctx_t *pctx, const iphdr_t *iphdr) {
//     ASSERT_PCTX(pctx);
//     ASSERT_IPHDR(iphdr);

//     printf("IP Hdr Dump:\n ");
//     dump_buffer_as_hex((const uint8_t *)&iphdr->header, iphdr->header_len, 4);
// }

// void    dump_icmphdr(const pingctx_t *pctx, const icmphdr_t *icmphdr) {
//     ASSERT_PCTX(pctx);
//     ASSERT_ICMPHDR(icmphdr);

//     uint8_t     type;
//     uint8_t     code;
//     uint16_t    ident;
//     uint16_t    seqnum;
    
//     const char  *fmt = "ICMP: type %d, code %d, size %d, id 0x%x, seq 0x%x\n";
//     switch (pctx->config.socket->ai_family) {
//         case AF_INET:
//             const struct icmphdr    *icmp4hdr = (const struct icmphdr *)&icmphdr->header.v4;
//             type = icmp4hdr->type;
//             code = icmp4hdr->code;
//             ident = ntohs(icmp4hdr->un.echo.id);
//             seqnum = ntohs(icmp4hdr->un.echo.sequence);
//             printf(fmt, type, code, icmphdr->header_len, ident, seqnum);
//             break;
//         case AF_INET6:
//             const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)&icmphdr->header.v6;
//             type = icmp6hdr->icmp6_type;
//             code = icmp6hdr->icmp6_code;
//             ident = ntohs(icmp6hdr->icmp6_id);
//             seqnum = ntohs(icmp6hdr->icmp6_seaq);
//             printf(fmt, type, code, icmphdr->header_len, ident, seqnum);
//             break;
//         default:
//             errno = EAFNOSUPPORT;
//     }
// }

// void    dump_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg) {
//     ASSERT_PCTX(pctx);
//     ASSERT_ICMPMSG(icmpmsg);
// }
