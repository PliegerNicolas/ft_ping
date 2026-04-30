// /* ************************************************************************** */
// /*                                                                            */
// /*                                                        :::      ::::::::   */
// /*   echo_response_parser.c                             :+:      :+:    :+:   */
// /*                                                    +:+ +:+         +:+     */
// /*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
// /*                                                +#+#+#+#+#+   +#+           */
// /*   Created: 2026/01/31 12:38:52 by nplieger          #+#    #+#             */
// /*   Updated: 2026/04/29 23:39:57 by nplieger         ###   ########.fr       */
// /*                                                                            */
// /* ************************************************************************** */

// #include "ping_icmp.h"

// /* * =============================== STATIC =============================== * */

// /* Validate ICMP request */

// static bool  validate_icmp_echo_response(
//     const pingctx_t *pctx,
//     const icmpmsg_t *icmpmsg_bldr,
//     const uint8_t *icmp_msg,
//     const size_t icmp_msg_len
// ) {
//     assert(pctx);
//     assert(icmpmsg_bldr);
//     assert(icmp_msg);
//     assert(icmp_msg_len > 0 && icmp_msg_len <= ICMP_MAX_MESSAGE_SIZE);

//     // // Debug: Dump ICMP message bytes
//     // printf("==============================\n");
//     // fprintf(stderr, "ICMP MSG (%zu bytes): ", icmp_msg_len);
//     // for (size_t dbg_i = 0; dbg_i < icmp_msg_len; ++dbg_i)
//     //     fprintf(stderr, "%02x ", icmp_msg[dbg_i]);
//     // fprintf(stderr, "\n");

//     icmphdr_t   *assumed_icmphdr = (icmphdr_t *)icmp_msg;
//     uint16_t    original_cksum, computed_cksum;
//     bool        has_valid_cksum = false, has_valid_type = false, has_valid_code = false, has_valid_ident = false, has_valid_seqnum = false;

//     if (icmp_msg_len == 0 || icmp_msg_len > ICMP_MAX_MESSAGE_SIZE)
//         return false;

//     switch(pctx->config.socket->ai_family) {
//         case AF_INET:
//             // Checksum
//             original_cksum = assumed_icmphdr->v4.checksum;
//             assumed_icmphdr->v4.checksum = 0;
//             computed_cksum = compute_checksum(icmp_msg, icmp_msg_len);
//             assumed_icmphdr->v4.checksum = original_cksum;
//             has_valid_cksum = (computed_cksum == original_cksum);
//             // Type
//             has_valid_type = (assumed_icmphdr->v4.type == ICMP_ECHOREPLY);
//             // Code
//             has_valid_code = (assumed_icmphdr->v4.code == 0);
//             // Ident
//             has_valid_ident = (assumed_icmphdr->v4.un.echo.id == htons(pctx->config.params.ident));
//             // Sequence number
//             has_valid_seqnum = (assumed_icmphdr->v4.un.echo.sequence == icmpmsg_bldr->data.header.v4.un.echo.sequence);
//             break;
//         case AF_INET6:
//             // Checksum
//             /*
//             *   We do not verify the cksum as the kernel should have already verified it for us or dropped the packet.
//             *   It does as we are using `IPPROTO_ICMPV6` protocol as specified here: https://datatracker.ietf.org/doc/html/rfc3542#section-3.1.
//             */
//            has_valid_cksum = true;
//             // Type
//             has_valid_type = (assumed_icmphdr->v6.icmp6_type == ICMP6_ECHO_REPLY);
//             // Code
//             has_valid_code = (assumed_icmphdr->v6.icmp6_code == 0);
//             // Ident
//             has_valid_ident = (assumed_icmphdr->v6.icmp6_id == htons(pctx->config.params.ident));
//             // Sequence number
//             has_valid_seqnum = (assumed_icmphdr->v6.icmp6_seq == icmpmsg_bldr->data.header.v6.icmp6_seq);
//             break;
//         default:
//             errno = EAFNOSUPPORT;
//             break;
//     }

//     // printf("DEBUG: ICMP response validation: cksum %s, type %s, code %s, ident %s, seqnum %s\n",
//     //     has_valid_cksum ? "valid" : "invalid",
//     //     has_valid_type ? "valid" : "invalid",
//     //     has_valid_code ? "valid" : "invalid",
//     //     has_valid_ident ? "valid" : "invalid",
//     //     has_valid_seqnum ? "valid" : "invalid"
//     // );

//     return has_valid_cksum && has_valid_type && has_valid_code && has_valid_ident && has_valid_seqnum;
// }

// static void parse_icmp_payload(pingctx_t *pctx, const uint8_t *icmp_msg, const size_t icmp_msg_len) {
//     assert(pctx);
//     assert(icmp_msg);
//     assert(icmp_msg_len > 0 && icmp_msg_len <= ICMP_MAX_MESSAGE_SIZE);

//     const size_t    icmp_hdr_size = get_icmphdr_size(pctx->config.socket->ai_family);
//     const uint8_t   *icmp_payload_cursor = icmp_msg;

//     // Skip ICMP header.
//     if (icmp_msg_len >= icmp_hdr_size)
//         icmp_payload_cursor += icmp_hdr_size;

//     // Extract timestamp from payload if it exists (enough space is available for it to exist).
//     if (icmp_msg_len >= (icmp_payload_cursor - icmp_msg) + sizeof(struct timespec)) {
//         struct timespec last_sent_icmp_msg;
//         memcpy(&last_sent_icmp_msg, icmp_payload_cursor, sizeof(last_sent_icmp_msg));
//         pctx->state.timers.last_sent_probe_time = last_sent_icmp_msg;
//         icmp_payload_cursor += sizeof(last_sent_icmp_msg);
//     }
// }

// /* * ============================== EXTERNAL ============================== * */

// exit_codes_t    parse_icmp_echo_response(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr, const uint8_t *icmp_msg, const size_t icmp_msg_len) {
//     assert(pctx);
//     assert(icmpmsg_bldr);
//     assert(icmp_msg);
//     assert(icmp_msg_len > 0 && icmp_msg_len <= ICMP_MAX_MESSAGE_SIZE);

//     const exit_codes_t  exit_code = validate_icmp_echo_response(pctx, icmpmsg_bldr, icmp_msg, icmp_msg_len) ? EC_SUCCESS : EC_NO_REPLY;
//     if (exit_code != EC_SUCCESS)
//         return exit_code;
//     parse_icmp_payload(pctx, icmp_msg, icmp_msg_len);
//     return EC_SUCCESS;
// }
