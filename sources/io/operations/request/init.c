/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:20:20 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* BOUNDS */

static bool in_request_buffer_bounds(const req_t *req, const uint8_t *ptr, const size_t size) {
    ASSERT_BASE_REQUEST(req);
    const uint8_t   *buffer_start = req->buffer;
    const uint8_t   *buffer_end = buffer_start + req->buffer_length;
    return ptr && (ptr >= buffer_start) && (ptr <= buffer_end) && (size <= (size_t)(buffer_end - ptr));
}

static bool in_request_icmp_payload_bounds(const req_t *req, const uint8_t *ptr, const size_t size) {
    ASSERT_BASE_REQUEST(req);

    if (!req->map.icmp.payload_start || !req->map.icmp.payload_end)
        return false;

    const uint8_t   *payload_start = req->map.icmp.payload_start;
    const uint8_t   *payload_end = req->map.icmp.payload_end;
    return ptr && (ptr >= payload_start) && (ptr < payload_end) && (size <= (size_t)(payload_end - ptr));
}

/* SETTERS */

static ssize_t   set_request_icmpV4_hdr(struct request_s *self, uint8_t *buffer_cursor, const pingctx_t *pctx) {
    ASSERT_BASE_REQUEST(self);
    assert(buffer_cursor);
    ASSERT_PCTX(pctx);

    if (!buffer_cursor)
        return -1;

    const struct icmphdr    icmp4hdr = {
        .type = ICMP_ECHO,
        .code = 0,
        .un.echo.id = htons(pctx->ident), // Will be set in `upsert`.
        .un.echo.sequence = htons(-1), // Each request increments it by 1. If we call `.upsert` before each request, it would make the initial value 0.
        .checksum = 0,
    };

    if (!in_request_buffer_bounds(self, buffer_cursor, sizeof(icmp4hdr)))
        return -1;
    memcpy(buffer_cursor, &icmp4hdr, sizeof(icmp4hdr));
    self->map.icmp.header = buffer_cursor;

    return sizeof(icmp4hdr);
}

static ssize_t   set_request_icmpV6_hdr(struct request_s *self, uint8_t *buffer_cursor, const pingctx_t *pctx) {
    ASSERT_BASE_REQUEST(self);
    assert(buffer_cursor);
    ASSERT_PCTX(pctx);

    if (!buffer_cursor)
        return -1;

    const struct icmp6_hdr  icmp6hdr = {
        .icmp6_type = ICMP6_ECHO_REQUEST,
        .icmp6_code = 0,
        .icmp6_id = htons(pctx->ident),
        .icmp6_seq = htons(-1), // Each request increments it by 1. If we call `.upsert` before each request, it would make the initial value 0.
        .icmp6_cksum = 0,
    };

    if (!in_request_buffer_bounds(self, buffer_cursor, sizeof(icmp6hdr)))
        return -1;

    memcpy(buffer_cursor, &icmp6hdr, sizeof(icmp6hdr));
    self->map.icmp.header = buffer_cursor;

    return sizeof(icmp6hdr);
}

static bool set_request_icmpVx_payload(struct request_s *self, uint8_t *buffer_cursor, const pingctx_t *pctx) {
    ASSERT_BASE_REQUEST(self);
    assert(buffer_cursor);
    ASSERT_PCTX(pctx);

    if (!buffer_cursor)
        return false;
    if (!self->map.icmp.header)
        return false;

    uint8_t         *payload_start = buffer_cursor;
    const uint8_t   *buffer_end = self->buffer + self->buffer_length;

    const size_t    target_payload_size = pctx->config->size;
    const size_t    max_payload_size = buffer_end - payload_start;
    const size_t    payload_size = MIN(target_payload_size, max_payload_size);

    uint8_t         *payload_end = payload_start + payload_size;

    if (!in_request_buffer_bounds(self, payload_start, payload_size))
        return false;

    self->map.icmp.payload_start = payload_start;
    self->map.icmp.payload_end = payload_end;
    return true; // Virtual pointer. No actual data is written in the buffer at this point. Refer to the other `set_request_icmpVx_payload_*` functions.
}

static ssize_t   set_request_icmpVx_payload_timespec(struct request_s *self, uint8_t *buffer_cursor) {
    ASSERT_BASE_REQUEST(self);
    assert(buffer_cursor);

    if (!buffer_cursor)
        return -1;
    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end)
        return -1;

    const struct timespec   zts = TIMESPEC_ZERO; // Will actually be set in `self->ops.upsert`. We just reserve space for it.
    if (!in_request_icmp_payload_bounds(self, buffer_cursor, sizeof(zts)))
        return 0;
    memcpy(buffer_cursor, &zts, sizeof(zts));
    self->map.icmp.payload_timespec = buffer_cursor;
    return sizeof(zts);
}

static ssize_t   set_request_icmpVx_payload_pattern(struct request_s *self, uint8_t *buffer_cursor, const pingctx_t *pctx) {
    ASSERT_BASE_REQUEST(self);
    assert(buffer_cursor);
    ASSERT_PCTX(pctx);

    if (!buffer_cursor)
        return -1;
    if (!self->map.icmp.payload_start || !self->map.icmp.payload_end)
        return -1;

    uint8_t *payload_pattern_start = buffer_cursor;

    if (payload_pattern_start == self->map.icmp.payload_end)
        return 0; // No room left for a pattern (e.g. `-s 0`, `-s 16`).
    if (!in_request_icmp_payload_bounds(self, payload_pattern_start, 0))
        return -1;
    
    const uint8_t   *payload_pattern_end = self->map.icmp.payload_end;
    const size_t    payload_pattern_size = payload_pattern_end - payload_pattern_start;

    fill_buffer_with_hex_pattern(payload_pattern_start, payload_pattern_size, pctx->config->hex_pattern);
    self->map.icmp.payload_pattern = payload_pattern_start;
    return payload_pattern_size;
}

/* * ============================== EXTERNAL ============================== * */

bool    init_icmpV4_request(struct request_s *self, const pingctx_t *pctx) {
    ASSERT_BASE_REQUEST(self);
    ASSERT_PCTX(pctx);

    if (self->buffer == NULL || self->buffer_length < ICMP_MIN_MESSAGE_SIZE || self->buffer_length > ICMP_MAX_MESSAGE_SIZE)
        return false;

    self->ops.clear(self);
    ASSERT_BASE_REQUEST(self);

    ssize_t written_bytes;
    
    written_bytes = set_request_icmpV4_hdr(self, self->buffer + self->icmp_msg_length, pctx);
    if (written_bytes <  0)
        return false;
    self->icmp_msg_length += written_bytes;

    if (!set_request_icmpVx_payload(self, self->buffer + self->icmp_msg_length, pctx))
        return false;

    written_bytes = set_request_icmpVx_payload_timespec(self, self->buffer + self->icmp_msg_length);
    if (written_bytes < 0)
        return false;
    self->icmp_msg_length += written_bytes;

    written_bytes = set_request_icmpVx_payload_pattern(self, self->buffer + self->icmp_msg_length, pctx);
    if (written_bytes < 0)
        return false;
    self->icmp_msg_length += written_bytes;

    return true;
}

bool    init_icmpV6_request(struct request_s *self, const pingctx_t *pctx) {
    ASSERT_BASE_REQUEST(self);
    ASSERT_PCTX(pctx);

    if (self->buffer == NULL || self->buffer_length < ICMP_MIN_MESSAGE_SIZE || self->buffer_length > ICMP_MAX_MESSAGE_SIZE)
        return false;

    self->ops.clear(self);
    ASSERT_BASE_REQUEST(self);

    ssize_t written_bytes;

    written_bytes = set_request_icmpV6_hdr(self, self->buffer + self->icmp_msg_length, pctx);
    if (written_bytes < 0)
        return false;
    self->icmp_msg_length += written_bytes;

    if (!set_request_icmpVx_payload(self, self->buffer + self->icmp_msg_length, pctx))
        return false;

    written_bytes = set_request_icmpVx_payload_timespec(self, self->buffer + self->icmp_msg_length);
    if (written_bytes < 0)
        return false;
    self->icmp_msg_length += written_bytes;

    written_bytes = set_request_icmpVx_payload_pattern(self, self->buffer + self->icmp_msg_length, pctx);
    if (written_bytes < 0)
        return false;
    self->icmp_msg_length += written_bytes;

    return true;
}
