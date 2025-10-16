/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   payload.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/14 00:57:47 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 00:22:51 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

// static uint16_t calc_icmp_checksum() {
//     return 0;
// }

// static void populate_payload(const uint8_t *payload[], const size_t payload_len) {
//     assert(payload);
// };

// static icmp_pkt_t build_icmp4_echo_request_packet(const uint16_t id, const uint16_t seq, const char *fill_pattern, const size_t payload_len) {
//     (void)fill_pattern;
//     (void)payload_len;

//     icmp_pkt_t  pkt = {
//         .protocol = ICMP_PROTO_V4,
//         .header.icmp4 = {
//             .type = ICMP_ECHO,
//             .code = 0,
//             .un.echo.id = htons(id),
//             .un.echo.sequence = htons(seq),
//             .checksum = 0,
//         },
//         .payload_len = payload_len,
//         .payload = {0},
//     };

//     populate_payload(pkt.payload, payload_len);
//     (void)calc_icmp_checksum;
//     return pkt;
// }

// static icmp_pkt_t build_icmp6_echo_request_packet(const char *fill_pattern, const size_t payload_len) {
//     (void)fill_pattern;
//     (void)payload_len;

//     icmp_pkt_t  pkt = {0};
//     (void)calc_icmp_checksum;
//     return pkt;
// }

/* * ============================== EXTERNAL ============================== * */

// icmp_pkt_t  build_icmp_echo_request_packet(const target_t target, const char *fill_pattern, const size_t payload_len) {
//     assert(target.socket.fd >= 0 && target.socket.protocol != ICMP_PROTO_UNKNOWN);

//     switch (target.icmp_protocol) {
//         case ICMP_PROTO_V4:
//             return build_icmp4_echo_request_packet(fill_pattern, payload_len);
//         case ICMP_PROTO_V6:
//             return build_icmp6_echo_request_packet(fill_pattern, payload_len);
//         default:
//             return (icmp_pkt_t) { .protocol = ICMP_PROTO_UNKNOWN };
//     }
// }

// // icmp_packet_t   build_icmp_echo_request_packet(icmp_protocol_t proto, const uint16_t id) {
// //     assert(proto != ICMP_PROTO_UNKNOWN);
    
// //     switch (proto) {
// //         case ICMP_PROTO_V4:
// //             return (icmp_packet_t) {
// //                 .protocol = proto,
// //                 .max_payload_size = ICMP_MAX_DATALEN,
// //                 .header.icmp4 = {
// //                     .type = ICMP_ECHO,
// //                     .code = 0,
// //                     .un.echo.id = htons(id),
// //                     .un.echo.sequence = htons(0),
// //                     .checksum = 0,
// //                 },
// //             };
// //         case ICMP_PROTO_V6:
// //             return (icmp_packet_t) {
// //                 .protocol = proto,
// //                 .max_payload_size = ICMPV6_MAX_DATALEN,
// //                 .header.icmp6 = {
// //                     .icmp6_type = ICMP6_ECHO_REQUEST,
// //                     .icmp6_code = 0,
// //                     .icmp6_cksum = 0,
// //                     .icmp6_dataun.icmp6_un_data16 = { htons(id), htons(0) },
// //                 },
// //             };
// //         default:
// //             return (icmp_packet_t) {
// //                 .protocol = ICMP_PROTO_UNKNOWN,
// //                 .max_payload_size = 0,
// //                 .header = {{0}},
// //             };
// //     }
// // }

// // bool    is_expected_icmp_echo_response(const icmp_packet_t *icmp_echo_request_packet) {
// //     assert(icmp_echo_request_packet);

// //     return false;
// // }
