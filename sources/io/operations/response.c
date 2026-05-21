/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   response.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:33:31 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/21 16:20:52 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

// typedef struct {
//     size_t hdr_size;
//     size_t options_size;
//     size_t total_size;
// } iphdr_size_t;

/* * =========================== STATIC: UTILS ============================ * */

// static inline bool  is_in_response_buffer_bounds(const resp_t *resp, const uint8_t *cursor, size_t size) {
//     ASSERT_RESPONSE(resp);
//     const uint8_t   *buffer_start = resp->buffer;
//     const uint8_t   *buffer_end = resp->buffer + sizeof(resp->buffer);
//     return cursor && cursor >= buffer_start && cursor < buffer_end && (cursor + size) <= buffer_end;
// }

// static iphdr_size_t guess_ip4hdr_size(const uint8_t *rcvd_buffer, const size_t rcvd_bytes) {
//     assert(rcvd_buffer);
//     assert(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE);

//     if (rcvd_bytes < sizeof(struct iphdr))
//         return (iphdr_size_t){0};

//     struct iphdr    ip4hdr = {0};
//     memcpy(&ip4hdr, rcvd_buffer, sizeof(ip4hdr));

//     const size_t    ip4hdr_base_size = sizeof(ip4hdr);
//     const size_t    ip4hdr_extended_size = ip4hdr.ihl * 4;

//     if (ip4hdr.version != 4)
//         return (iphdr_size_t){0};
//     if (ip4hdr_extended_size < ip4hdr_base_size || ip4hdr_extended_size > rcvd_bytes)
//         return (iphdr_size_t){0};
//     if (compute_checksum(rcvd_buffer, ip4hdr_extended_size) != 0)
//         return (iphdr_size_t){0};

//     return (iphdr_size_t){
//         .hdr_size = ip4hdr_base_size,
//         .options_size = ip4hdr_extended_size - ip4hdr_base_size,
//     };
// };

// static iphdr_size_t guess_ip6hdr_size(const uint8_t *rcvd_buffer, const size_t rcvd_bytes) {
//     assert(rcvd_buffer);
//     assert(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE);

//     if (rcvd_bytes < sizeof(struct ip6_hdr))
//         return (iphdr_size_t){0};

//     struct ip6_hdr  ip6hdr = {0};
//     memcpy(&ip6hdr, rcvd_buffer, sizeof(ip6hdr));

//     const size_t    ip6hdr_base_size = sizeof(ip6hdr);
//     size_t          ip6hdr_extended_size;

//     if ((ip6hdr.ip6_vfc >> 4) != 6)
//         return (iphdr_size_t){0};

//     ip6hdr_extended_size = ip6hdr_base_size + 0;

//     if (ip6hdr_extended_size < ip6hdr_base_size || ip6hdr_extended_size > rcvd_bytes)
//         return (iphdr_size_t){0};

//     /**
//      * See [RFC 3542: Section 3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1)
//      * TL;DR: We let the kernel and network stack handle the checksum check for incoming IPv6 packets for us.
//      * It does so because we use IPPROTO_ICMPV6 as the protocol when creating the socket.
//     */

//     return (iphdr_size_t){
//         .hdr_size = ip6hdr_base_size,
//         .options_size = ip6hdr_extended_size - ip6hdr_base_size,
//     };
// };

// /* XXX */

// // void    parse_msghdr_anciliary_data(pingctx_t *pctx, icmpresp_t *icmpresp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_ICMPRESP(icmpresp);

// //     struct msghdr *msghdr = pctx->io.msghdr;

// //     #define IS_CMSG(c, lvl, type) (c->cmsg_level == (lvl) && c->cmsg_type == (type))
// //     #define CMSG_DATA_SIZE(c) ((c->cmsg_len > CMSG_LEN(0)) ? c->cmsg_len - CMSG_LEN(0) : 0)
// //     for (struct cmsghdr *c = CMSG_FIRSTHDR(msghdr); c; c = CMSG_NXTHDR(msghdr, c)) {
// //         const void   *data = CMSG_DATA(c);
// //         const size_t data_len = CMSG_DATA_SIZE(c);

// //         // We do not work with enough anciliary types to justify a switch case statement.
// //         // Careful: data_len must always be <= of the storage type.
// //         if (IS_CMSG(c, IPPROTO_IP, IP_RECVTTL) && data_len == sizeof(unsigned char))
// //             memcpy(&icmpresp->netinfo.hop_limit, data, sizeof(unsigned char));
// //         else if (IS_CMSG(c, IPPROTO_IPV6, IPV6_HOPLIMIT) && data_len == sizeof(int))
// //             memcpy(&icmpresp->netinfo.hop_limit, data, sizeof(int));
// //         else if (IS_CMSG(c, SOL_SOCKET, SO_TIMESTAMPNS) && data_len == sizeof(struct timespec))
// //             memcpy(&icmpresp->timers.rcvd_time, data, sizeof(struct timespec));
// //     }
// //     #undef IS_CMSG
// //     #undef CMSG_DATA_SIZE
// // }

// // void    parse_iphdr_anciliary_data(const pingctx_t *pctx, const iphdr_t *iphdr, icmpresp_t *icmpresp) {
// //     ASSERT_PCTX(pctx);
// //     ASSERT_IPHDR(iphdr);
// //     ASSERT_ICMPRESP(icmpresp);

// //     const int   ai_family = pctx->config.socket->ai_family;

// //     if (iphdr->header_len == 0)
// //         return;

// //     switch (ai_family) {
// //         case AF_INET:
// //             icmpresp->netinfo.hop_limit = iphdr->header.v4.ttl;
// //             break;
// //         case AF_INET6:
// //             icmpresp->netinfo.hop_limit = iphdr->header.v6.ip6_hlim;
// //             break;
// //         default:
// //             errno = EAFNOSUPPORT;
// //             break;
// //     }
// // }

/* * ============================ STATIC: OPS ============================= * */

// /* CLEAR */

// static void clear_response_common(struct response_s *self) {
//     ASSERT_RESPONSE(self);

//     typeof(self->ops)   saved_ops = self->ops;
//     *self = (struct response_s){0};
//     self->ops = saved_ops;

//     ASSERT_CLEARED_RESPONSE(self);
// }

// /* PROCESS */

// /** @note Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use. */
// static void _process_response_icmpX_success_payload(struct response_s *self, uint8_t *buffer_cursor, size_t remaining_payload_size) {
//     ASSERT_PROCESSED_RESPONSE(self); // pas sûr
//     assert(buffer_cursor && *buffer_cursor);
//     assert(remaining_payload_size);

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     {
//         if (is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct timespec))) {
//             self->map.icmp.success.payload_timespec = buffer_cursor;
//             buffer_cursor += sizeof(struct timespec);
//             remaining_payload_size -= sizeof(struct timespec);
//         }
//     }

//     {
//         if (remaining_payload_size > 0) {
//             self->map.icmp.success.payload_pattern = buffer_cursor;
//             buffer_cursor += remaining_payload_size;
//             remaining_payload_size = 0;
//         }
//     }
// }

// /** @note Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use. */
// static void _process_response_icmp4_error_payload(struct response_s *self, uint8_t *buffer_cursor, size_t remaining_payload_size) {
//     ASSERT_PROCESSED_RESPONSE(self); // pas sûr
//     assert(buffer_cursor);
//     assert(remaining_payload_size);

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     {
//         const iphdr_size_t  source_ip4hdr_size = guess_ip4hdr_size(buffer_cursor, remaining_payload_size);

//         if (source_ip4hdr_size.hdr_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, source_ip4hdr_size.hdr_size)) {
//             self->map.icmp.error.source_iphdr = buffer_cursor;
//             buffer_cursor += source_ip4hdr_size.hdr_size;
//             remaining_payload_size -= source_ip4hdr_size.hdr_size;
//         }

//         if (source_ip4hdr_size.options_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, source_ip4hdr_size.options_size)) {
//             self->map.icmp.error.source_ip_extension_headers = buffer_cursor;
//             buffer_cursor += source_ip4hdr_size.options_size;
//             remaining_payload_size -= source_ip4hdr_size.options_size;
//         }
//     }

//     {
//         if (is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct icmphdr))) {
//             self->map.icmp.error.source_icmphdr = buffer_cursor;
//             buffer_cursor += sizeof(struct icmphdr);
//             remaining_payload_size -= sizeof(struct icmphdr);
//         }
//     }
// }

// /** @note Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use. */
// static void _process_response_icmp6_error_payload(struct response_s *self, uint8_t *buffer_cursor, size_t remaining_payload_size) {
//     ASSERT_PROCESSED_RESPONSE(self); // pas sûr
//     assert(buffer_cursor);
//     assert(remaining_payload_size);

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     {
//         const iphdr_size_t  source_ip6hdr_size = guess_ip6hdr_size(buffer_cursor, remaining_payload_size);

//         if (source_ip6hdr_size.hdr_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, source_ip6hdr_size.hdr_size)) {
//             self->map.icmp.error.source_iphdr = buffer_cursor;
//             buffer_cursor += source_ip6hdr_size.hdr_size;
//             remaining_payload_size -= source_ip6hdr_size.hdr_size;
//         }

//         if (source_ip6hdr_size.options_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, source_ip6hdr_size.options_size)) {
//             self->map.icmp.error.source_ip_extension_headers = buffer_cursor;
//             buffer_cursor += source_ip6hdr_size.options_size;
//             remaining_payload_size -= source_ip6hdr_size.options_size;
//         }
//     }

//     {
//         if (is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct icmphdr))) {
//             self->map.icmp.error.source_icmphdr = buffer_cursor;
//             buffer_cursor += sizeof(struct icmphdr);
//             remaining_payload_size -= sizeof(struct icmphdr);
//         }
//     }
// }

// /** @note Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use. */
// static void process_ipv4_response(struct response_s *self, uint8_t *rcvd_buffer, const size_t rcvd_bytes) {
//     ASSERT_CLEARED_RESPONSE(self);
//     assert(rcvd_buffer);
//     assert(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE);

//     // We proceed blindly. This functions does not validate anything. See `is_valid_ipv4_response`.

//     self->buffer = rcvd_buffer;
//     self->icmp_packet_length = rcvd_bytes;
//     self->icmp_message_length = rcvd_bytes;

//     uint8_t *buffer_cursor = self->buffer;

//     {
//         const iphdr_size_t  ip4hdr_size = guess_ip4hdr_size(rcvd_buffer, rcvd_bytes);

//         if (ip4hdr_size.hdr_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, ip4hdr_size.hdr_size)) {
//             self->map.ip.header = buffer_cursor;
//             buffer_cursor += ip4hdr_size.hdr_size;
//             self->icmp_message_length -= ip4hdr_size.hdr_size;
//         }

//         if (ip4hdr_size.options_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, ip4hdr_size.options_size)) {
//             self->map.ip.extension_headers = buffer_cursor;
//             buffer_cursor += ip4hdr_size.options_size;
//             self->icmp_message_length -= ip4hdr_size.options_size;
//         }
//     }

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct icmphdr)))
//             return;
//         self->map.icmp.header = buffer_cursor;
//         buffer_cursor += sizeof(struct icmphdr);
//     }

//     const size_t    remaining_payload_size = (rcvd_buffer + rcvd_bytes) - buffer_cursor;

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     _process_response_icmpX_success_payload(self, buffer_cursor, remaining_payload_size);
//     _process_response_icmp4_error_payload(self, buffer_cursor, remaining_payload_size);
// }

// /** @note Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use. */
// static void process_ipv6_response(struct response_s *self, uint8_t *rcvd_buffer, const size_t rcvd_bytes) {
//     ASSERT_RESPONSE(self);
//     assert(rcvd_buffer);
//     assert(rcvd_bytes >= ICMP_MIN_PACKET_SIZE && rcvd_bytes <= ICMP_MAX_PACKET_SIZE);
    
//     // We proceed blindly. This functions does not validate anything. See `is_valid_ipv6_response`.

//     self->buffer = rcvd_buffer;
//     self->icmp_packet_length = rcvd_bytes;
//     self->icmp_message_length = rcvd_bytes;

//     uint8_t *buffer_cursor = self->buffer;

//     {
//         const iphdr_size_t  ip6hdr_size = guess_ip6hdr_size(rcvd_buffer, rcvd_bytes);

//         if (ip6hdr_size.hdr_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, ip6hdr_size.hdr_size)) {
//             self->map.ip.header = buffer_cursor;
//             buffer_cursor += ip6hdr_size.hdr_size;
//             self->icmp_message_length -= ip6hdr_size.hdr_size;
//         }

//         if (ip6hdr_size.options_size > 0 && is_in_response_buffer_bounds(self, buffer_cursor, ip6hdr_size.options_size)) {
//             self->map.ip.extension_headers = buffer_cursor;
//             buffer_cursor += ip6hdr_size.options_size;
//             self->icmp_message_length -= ip6hdr_size.options_size;
//         }
//     }

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, sizeof(struct icmp6_hdr)))
//             return;
//         self->map.icmp.header = buffer_cursor;
//         buffer_cursor += sizeof(struct icmp6_hdr);
//     }

//     const size_t    remaining_payload_size = (rcvd_buffer + rcvd_bytes) - buffer_cursor;

//     {
//         if (!is_in_response_buffer_bounds(self, buffer_cursor, remaining_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     _process_response_icmpX_success_payload(self, buffer_cursor, remaining_payload_size);
//     _process_response_icmp6_error_payload(self, buffer_cursor, remaining_payload_size);
// }

// /* IS_WELL_FORMED */

// static bool _is_well_formed_icmpX_success_payload(const struct response_s *self, const req_t *reference_req, const pingctx_t *pctx) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_REQUEST(reference_req);
//     ASSERT_PCTX(pctx);

//     assert((bool)self->map.icmp.payload == (bool)reference_req->map.icmp.payload);
//     assert((bool)self->map.icmp.success.payload_timespec == (bool)reference_req->map.icmp.payload_timespec);
//     assert((bool)self->map.icmp.success.payload_pattern == (bool)reference_req->map.icmp.payload_pattern);

//     const bool  has_payload_timespec = self->map.icmp.success.payload_timespec && reference_req->map.icmp.payload_timespec;
//     if (has_payload_timespec) {
//         struct timespec ts;
//         memcpy(&ts, self->map.icmp.success.payload_timespec, sizeof(ts));
        
//         const bool  has_valid_payload_timespec = timespec_cmp(ts, pctx->state.timers.last_sent_request_time) <= 0;
//         if (!has_valid_payload_timespec)
//             return false;
//     }
    
//     const bool  has_payload_pattern = self->map.icmp.success.payload_pattern && reference_req->map.icmp.payload_pattern;
//     if (has_payload_pattern) {
//         const size_t    ref_payload_pattern_size = (reference_req->buffer + reference_req->length) - reference_req->map.icmp.payload_pattern;
//         const size_t    resp_payload_pattern_size = (self->buffer + self->icmp_packet_length) - self->map.icmp.success.payload_pattern;
//         const size_t    min_pattern_size = MIN(ref_payload_pattern_size, resp_payload_pattern_size);
        
//         const bool      has_valid_payload_pattern = memcmp(self->map.icmp.success.payload_pattern, reference_req->map.icmp.payload_pattern, min_pattern_size) == 0;
//         if (!has_valid_payload_pattern)
//             return false;
//     }

//     return true;
// }

// static bool _is_well_formed_icmpX_error_payload(const struct response_s *self, const req_t *reference_req, const pingctx_t *pctx) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_REQUEST(reference_req);
//     ASSERT_PCTX(pctx);

//     assert((bool)self->map.icmp.payload == (bool)reference_req->map.icmp.payload);


//     // TODO

//     // const bool  has_payload_timespec = self->map.icmp.payload_timespec && reference_req->map.icmp.payload_timespec;
//     // if (has_payload_timespec) {
//     //     struct timespec ts;
//     //     memcpy(&ts, self->map.icmp.payload_timespec, sizeof(ts));
        
//     //     const bool  has_valid_payload_timespec = timespec_cmp(ts, pctx->state.timers.last_sent_request_time) <= 0;
//     //     if (!has_valid_payload_timespec)
//     //         return false;
//     // }
    
//     // const bool  has_payload_pattern = self->map.icmp.payload_pattern && reference_req->map.icmp.payload_pattern;
//     // if (has_payload_pattern) {
//     //     const size_t    ref_payload_pattern_size = (reference_req->buffer + reference_req->length) - reference_req->map.icmp.payload_pattern;
//     //     const size_t    resp_payload_pattern_size = (*self->buffer + self->icmp_packet_length) - self->map.icmp.payload_pattern;
//     //     const size_t    min_pattern_size = MIN(ref_payload_pattern_size, resp_payload_pattern_size);
        
//     //     const bool      has_valid_payload_pattern = memcmp(self->map.icmp.payload_pattern, reference_req->map.icmp.payload_pattern, min_pattern_size) == 0;
//     //     if (!has_valid_payload_pattern)
//     //         return false;
//     // }

//     return true;
// }

// /** @param reference_req Should match the last sent `req_t *`. It might not be related to the current processed `response_t *`. */
// static bool is_well_formed_ipv4_response(const struct response_s *self, const req_t *reference_req, const pingctx_t *pctx) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_REQUEST(reference_req);
//     ASSERT_PCTX(pctx);

//     const struct icmphdr    *ref_icmp4hdr = (const struct icmphdr *)reference_req->map.icmp.header;
//     const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;

//     /**
//      * `self`has been built using `process_ipv4_response`.
//      * Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use.
//     */

//     const bool  has_icmp_header = (self->map.icmp.header != NULL);
//     if (!has_icmp_header)
//         return false;

//     const bool  is_corrupted = compute_checksum(self->map.icmp.header, self->icmp_message_length) != 0;
//     if (is_corrupted)
//         return false;

//     const bool  is_echo_reply = (icmp4hdr->type == ICMP_ECHOREPLY) && (icmp4hdr->code == 0);

//     if (is_echo_reply) {
//         const bool  has_expected_size = self->icmp_message_length == reference_req->length;
//         if (!has_expected_size)
//             return false;

//         const uint16_t  max_seqnum = ntohs(ref_icmp4hdr->un.echo.sequence);
//         const bool  has_valid_seqnum = (ntohs(icmp4hdr->un.echo.sequence) <= max_seqnum);
//         if (!has_valid_seqnum)
//             return false;

//         const bool  has_valid_payload = _is_well_formed_icmpX_success_payload(self, reference_req, pctx);
//         if (!has_valid_payload)
//             return false;

//         return true;
//     } else {
//         const bool  has_expected_size = (self->icmp_message_length >= ICMP_MIN_ERROR_MESSAGE_SIZE) && (self->icmp_message_length <= ICMP_MAX_ERROR_MESSAGE_SIZE);
//         if (!has_expected_size)
//             return false;

//         const bool  has_valid_payload = _is_well_formed_icmpX_error_payload(self, reference_req, pctx);
//         if (!has_valid_payload)
//             return false;

//         return true;
//     }
// }

// /** @param reference_req Should match the last sent `req_t *`. It might not be related to the current processed `response_t *`. */
// static bool is_well_formed_ipv6_response(const struct response_s *self, const req_t *reference_req, const pingctx_t *pctx) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_REQUEST(reference_req);
//     ASSERT_PCTX(pctx);

//     const struct icmp6_hdr  *ref_icmp6hdr = (const struct icmp6_hdr *)reference_req->map.icmp.header;
//     const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;

//     /**
//      * `self`has been built using `process_ipv4_response`.
//      * Any set pointer in `self->map` guarentees the affiliated content is in bounds and available for use.
//     */

//     const bool  has_icmp_header = (self->map.icmp.header != NULL);
//     if (!has_icmp_header)
//         return false;

//     const bool  is_corrupted = compute_checksum(self->map.icmp.header, self->icmp_message_length) != 0;
//     if (is_corrupted)
//         return false;

//     const bool  is_an_echo_reply = (icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY) && (icmp6hdr->icmp6_code == 0);
//     if (is_an_echo_reply) {
//         const bool  has_expected_size = self->icmp_message_length == reference_req->length;
//         if (!has_expected_size)
//             return false;

//         const uint16_t  max_seqnum = ntohs(ref_icmp6hdr->icmp6_seq);
//         const bool      has_valid_seqnum = (ntohs(icmp6hdr->icmp6_seq) <= max_seqnum);
//         if (!has_valid_seqnum)
//             return false;

//         const bool  has_valid_payload = _is_well_formed_icmpX_success_payload(self, reference_req, pctx);
//         if (!has_valid_payload)
//             return false;

//         return true;
//     } else {
//         const bool  has_expected_size = (self->icmp_message_length >= ICMP_MIN_ERROR_MESSAGE_SIZE) && (self->icmp_message_length <= ICMP_MAX_ERROR_MESSAGE_SIZE);
//         if (!has_expected_size)
//             return false;

//         const bool  has_valid_payload = _is_well_formed_icmpX_error_payload(self, reference_req, pctx);
//         if (!has_valid_payload)
//             return false;

//         return true;
//     }
// }

// /* IS_SOLICITED */

// static bool is_solicited_ipv4_response(const struct response_s *self, const pingctx_t *pctx, const pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);

//     if (!self->state.is_well_formed)
//         return false;

//     const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;
//     uint16_t                ident;

//     if (self->ops.is_echo_reply(self)) {
//         ident = ntohs(icmp4hdr->un.echo.id);
//     } else {
//         const struct iphdr      *source_ip4hdr = (const struct iphdr *)self->map.icmp.payload;
//         const size_t            source_ip4hdr_size = (source_ip4hdr->ihl * 4);
//         const struct icmphdr    *source_icmp4hdr = (const struct icmphdr *)(self->map.icmp.payload + source_ip4hdr_size);
//         ident = ntohs(source_icmp4hdr->un.echo.id);
//     }

//     if (pctx->config.params.ident != ident)
//         return false;

//     return (icmp4hdr->type == ICMP_ECHOREPLY)
//         || (icmp4hdr->type == ICMP_TIME_EXCEEDED)
//         || (icmp4hdr->type == ICMP6_DST_UNREACH);
// }

// static bool is_solicited_ipv6_response(const struct response_s *self, const pingctx_t *pctx, const pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);

//     if (!self->state.is_well_formed)
//         return false;

//     const struct icmp6_hdr    *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;

//     if (pctx->config.params.ident != ntohs(icmp6hdr->icmp6_id))
//         return false;

//     return (icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY)
//         || (icmp6hdr->icmp6_type == ICMP6_TIME_EXCEEDED)
//         || (icmp6hdr->icmp6_type == ICMP6_DST_UNREACH);
// }

// /* IS_ECHO_REPLY */

// static bool is_ipv4_echo_reply(const struct response_s *self) {
//     ASSERT_PROCESSED_RESPONSE(self);

//     if (!self->state.is_well_formed || !self->state.is_solicited)
//         return false;
//     const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;
//     return icmp4hdr->type == ICMP_ECHOREPLY && icmp4hdr->code == 0;
// }

// static bool is_ipv6_echo_reply(const struct response_s *self) {
//     ASSERT_PROCESSED_RESPONSE(self);

//     if (!self->state.is_well_formed || !self->state.is_solicited)
//         return false;
//     const struct icmp6_hdr    *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;
//     return icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY && icmp6hdr->icmp6_code == 0;
// }


// /* IS_DUPLICATE */

// static bool is_duplicate_ipv4_response(const struct response_s *self, const pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PIO(pio);

//     const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;
//     return RCVD_BITMAP_BIT_ISSET(pio->rcvd_bitmap, ntohs(icmp4hdr->un.echo.sequence));
// }

// static bool is_duplicate_ipv6_response(const struct response_s *self, const pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PIO(pio);

//     const struct icmp6_hdr    *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;
//     return RCVD_BITMAP_BIT_ISSET(pio->rcvd_bitmap, ntohs(icmp6hdr->icmp6_seq));
// }

// /* MARK AS RECEIVED */

// static void mark_ipv4_response_as_received(const struct response_s *self, pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PIO(pio);

//     const struct icmphdr    *icmp4hdr = (const struct icmphdr *)self->map.icmp.header;
//     RCVD_BITMAP_BIT_SET(pio->rcvd_bitmap, ntohs(icmp4hdr->un.echo.sequence));
// }

// static void mark_ipv6_response_as_received(const struct response_s *self, pingio_t *pio) {
//     ASSERT_PROCESSED_RESPONSE(self);
//     ASSERT_PIO(pio);

//     const struct icmp6_hdr    *icmp6hdr = (const struct icmp6_hdr *)self->map.icmp.header;
//     RCVD_BITMAP_BIT_SET(pio->rcvd_bitmap, ntohs(icmp6hdr->icmp6_seq));
// }

/* * ============================== EXTERNAL ============================== * */

resp_t   new_response(const sock_t *socket) {
    ASSERT_SOCKET(socket);

    switch(socket->ai_family) {
        case AF_INET:
            return (resp_t) {
                .ops = {
                    .clear = clear_response,
                    .process = process_ipV4_response,
                    .is_well_formed = is_well_formed_ipV4_response,
                    .is_solicited = is_solicited_icmpV4_response,
                    .has_echo_reply_type = has_icmpV4_echo_reply_type,
                    .has_solicited_reply_type = has_icmpV4_solicited_reply_type,
                    .parse_icmphdr = parse_icmpV4_hdr,
                    .parse_iphdr = parse_ipV4_hdr,
                },
            };
        case AF_INET6:
            return (resp_t) {
                .ops = {
                    .clear = clear_response,
                    .process = process_ipV6_response,
                    .is_well_formed = is_well_formed_ipV6_response,
                    .is_solicited = is_solicited_icmpV6_response,
                    .has_echo_reply_type = has_icmpV6_echo_reply_type,
                    .has_solicited_reply_type = has_icmpV6_solicited_reply_type,
                    .parse_icmphdr = parse_icmpV6_hdr,
                    .parse_iphdr = parse_ipV6_hdr,
                },
            };
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected socket ai_family.");
            return (resp_t){0};
    }
}
