/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:39:22 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/19 20:45:24 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =========================== STATIC: UTILS ============================ * */

// static inline bool  is_in_request_buffer_bounds(const req_t *req, const uint8_t *cursor, size_t size) {
//     assert(req);
//     const uint8_t   *buffer_start = req->buffer;
//     const uint8_t   *buffer_end = req->buffer + sizeof(req->buffer);
//     return cursor && cursor >= buffer_start && cursor < buffer_end && (cursor + size) <= buffer_end;
// }

// static size_t   write_in_request_buffer(req_t *req, uint8_t **cursor, const void *data, const size_t size) {
//     assert(req);
//     assert(cursor && *cursor);

//     if (!is_in_request_buffer_bounds(req, *cursor, size))
//         return 0;

//     if (data && size > 0)
//         memcpy(*cursor, data, size);

//     req->length += size;
//     *cursor += size;

//     return size;
// }

/* * ============================ STATIC: OPS ============================= * */

// /* INIT */

// void    init_ipv4_request(struct request_s *self, const pingctx_t *pctx) {
//     assert(self);
//     assert(memcmp(&self->buffer, &(typeof(self->buffer)){0}, sizeof(self->buffer)) == 0 && self->length == 0);
//     assert(memcmp(&self->map, &(typeof(self->map)){0}, sizeof(self->map)) == 0);

//     uint8_t *buffer_cursor = self->buffer;
//     uint8_t *prev_buffer_cursor = NULL;

//     {
//         const struct icmphdr    icmp4hdr = {
//             .type = ICMP_ECHO,
//             .code = 0,
//             .un.echo.id = htons(pctx->config.params.ident),
//             .un.echo.sequence = htons(-1), // Each request increments it by 1. This makes the initial value 0.
//             .checksum = 0,
//         };

//         prev_buffer_cursor = buffer_cursor;
//         if (write_in_request_buffer(self, &buffer_cursor, &icmp4hdr, sizeof(icmp4hdr)) == 0) {
//             assert(0 && "Failed to write ICMP header in request buffer.");
//             errno = EOVERFLOW;
//             return;
//         }
//         self->map.icmp.header = prev_buffer_cursor;
//     }

//     {
//         // Payload is a virtual pointer. Refer to payload_* pointers for the actual data.
//         prev_buffer_cursor = buffer_cursor;
//         if (!is_in_request_buffer_bounds(self, buffer_cursor, pctx->config.params.icmp_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     size_t  remaining_payload_size = pctx->config.params.icmp_payload_size;

//     {
//         const struct timespec   zero_timespec = TIMESPEC_ZERO;

//         if (remaining_payload_size >= sizeof(zero_timespec)) {
//             prev_buffer_cursor = buffer_cursor;
//             if (write_in_request_buffer(self, &buffer_cursor, &zero_timespec, sizeof(zero_timespec)) == 0)
//                 return;
//             self->map.icmp.payload_timespec = prev_buffer_cursor;
//             remaining_payload_size -= sizeof(zero_timespec);   
//         }
//     }

//     {
//         if (remaining_payload_size > 0) {
//             prev_buffer_cursor = buffer_cursor;
//             if (write_in_request_buffer(self, &buffer_cursor, NULL, remaining_payload_size) == 0)
//                 return;
//             fill_buffer_with_hex_pattern(prev_buffer_cursor, remaining_payload_size, pctx->config.params.hex_pattern);
//             self->map.icmp.payload_pattern = prev_buffer_cursor;
//         }
//     }
// }

// void    init_ipv6_request(struct request_s *self, const pingctx_t *pctx) {
//     assert(self);
//     assert(memcmp(&self->buffer, &(typeof(self->buffer)){0}, sizeof(self->buffer)) == 0 && self->length == 0);
//     assert(memcmp(&self->map, &(typeof(self->map)){0}, sizeof(self->map)) == 0);

//     uint8_t *buffer_cursor = self->buffer;
//     uint8_t *prev_buffer_cursor = NULL;

//     {
//         const struct icmp6_hdr    icmp6hdr = {
//             .icmp6_type = ICMP6_ECHO_REQUEST,
//             .icmp6_code = 0,
//             .icmp6_id = htons(pctx->config.params.ident),
//             .icmp6_seq = htons(-1), // Each request increments it by 1. This makes the initial value 0.
//             .icmp6_cksum = 0,
//         };

//         prev_buffer_cursor = buffer_cursor;
//         if (write_in_request_buffer(self, &buffer_cursor, &icmp6hdr, sizeof(icmp6hdr)) == 0) {
//             assert(0 && "Failed to write ICMP header in request buffer.");
//             errno = EOVERFLOW;
//             return;
//         }
//         self->map.icmp.header = prev_buffer_cursor;
//     }

//     {
//         // Payload is a virtual pointer. Refer to payload_* pointers for the actual data.
//         prev_buffer_cursor = buffer_cursor;
//         if (!is_in_request_buffer_bounds(self, buffer_cursor, pctx->config.params.icmp_payload_size))
//             return;
//         self->map.icmp.payload = buffer_cursor;
//     }

//     size_t  remaining_payload_size = pctx->config.params.icmp_payload_size;

//     {
//         const struct timespec   zero_timespec = TIMESPEC_ZERO;

//         if (remaining_payload_size >= sizeof(zero_timespec)) {
//             prev_buffer_cursor = buffer_cursor;
//             if (write_in_request_buffer(self, &buffer_cursor, &zero_timespec, sizeof(zero_timespec)) == 0)
//                 return;
//             self->map.icmp.payload_timespec = prev_buffer_cursor;
//             remaining_payload_size -= sizeof(zero_timespec);   
//         }
//     }

//     {
//         if (remaining_payload_size > 0) {
//             prev_buffer_cursor = buffer_cursor;
//             if (write_in_request_buffer(self, &buffer_cursor, NULL, remaining_payload_size) == 0)
//                 return;
//             fill_buffer_with_hex_pattern(prev_buffer_cursor, remaining_payload_size, pctx->config.params.hex_pattern);
//             self->map.icmp.payload_pattern = prev_buffer_cursor;
//         }
//     }
// }

// /* UPSERT */

// void    upsert_ipv4_request(struct request_s *self) {
//     ASSERT_REQUEST(self);

//     struct icmphdr  *icmp4hdr = (struct icmphdr*)self->map.icmp.header;

//     // 1. Increment seqnum.
//     icmp4hdr->un.echo.sequence = htons(ntohs(icmp4hdr->un.echo.sequence) + 1);

//     // 2. Update payload timespec if set.
//     if (self->map.icmp.payload_timespec) {
//         const struct timespec   now = timespec_now();
//         memcpy(self->map.icmp.payload_timespec, &now, sizeof(now));
//     }

//     // 3. Recompute checksum.
//     icmp4hdr->checksum = 0;
//     icmp4hdr->checksum = compute_checksum(self->buffer, self->length);
// }

// void    upsert_ipv6_request(struct request_s *self) {
//     ASSERT_REQUEST(self);

//     struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr*)self->map.icmp.header;

//     // 1. Increment seqnum.
//     icmp6hdr->icmp6_seq = htons(ntohs(icmp6hdr->icmp6_seq) + 1);

//     // 2. Update payload timespec if set.
//     if (self->map.icmp.payload_timespec) {
//         const struct timespec   now = timespec_now();
//         memcpy(self->map.icmp.payload_timespec, &now, sizeof(now));
//     }

//     // 3. Recompute checksum.
//     /**
//      * See [RFC 3542: Section 3.1](https://datatracker.ietf.org/doc/html/rfc3542#section-3.1)
//      * TL;DR: We let the kernel and network stack handle the checksum calculation for outgoing ICMPv6 messages for us.
//      * It does so because we use IPPROTO_ICMPV6 as the protocol when creating the socket (such as enforced by `ASSERT_PIO()`).
//     */
//     icmp6hdr->icmp6_cksum = 0;
// }

// /* SEND NEXT PROBE */

// static bool send_next_probe(struct request_s *self, pingctx_t *pctx, const pingio_t *pio) {
//     ASSERT_REQUEST(self);
//     ASSERT_PCTX(pctx);
//     ASSERT_PIO(pio);

//     self->ops.upsert(self);

//     const ssize_t   sent_bytes = sendto(
//         pio->socket->fd,
//         self->buffer,
//         self->length,
//         0,
//         (struct sockaddr*)&pio->dest.addr->sockaddr,
//         pio->dest.addr->sockaddr_len
//     );

//     if (sent_bytes < 0 || (size_t)sent_bytes != self->length)
//         return ping_error(0, errno, "sendto failed"), false;

//     pctx->state.timers.last_sent_request_time = timespec_now();
//     pctx->state.probes.sent += 1;

//     put_ping_request(pctx, self);
//     return true;
// }

/* * ============================== EXTERNAL ============================== * */

req_t   new_request(const sock_t *socket) {
    ASSERT_SOCKET(socket);

    switch(socket->ai_family) {
        case AF_INET:
            return (req_t) {
                .ops = {
                    .clear = clear_request,
                    .init = init_icmpV4_request,
                    .upsert = upsert_icmpV4_request,
                    .send = send_request,
                    .parse_icmphdr = parse_icmpV4_hdr,
                },
            };
        case AF_INET6:
            return (req_t) {
                .ops = {
                    .clear = clear_request,
                    .init = init_icmpV6_request,
                    .upsert = upsert_icmpV6_request,
                    .send = send_request,
                    .parse_icmphdr = parse_icmpV6_hdr,
                },
            };
        default:
            errno = EAFNOSUPPORT;
            assert(0 && "Unexpected socket ai_family.");
            return (req_t){0};
    }
}
