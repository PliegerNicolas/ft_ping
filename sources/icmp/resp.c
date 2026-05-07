/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   resp.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/06 08:21:53 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/07 14:45:58 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"
#include "ping.h"


/* * =============================== STATIC =============================== * */

static inline bool  in_icmpmsg_bounds(const icmpresp_t *resp, const uint8_t *ptr) {
    assert(resp->length > ICMP_MIN_MESSAGE_SIZE && resp->length <= ICMP_MAX_MESSAGE_SIZE);
    return ptr >= resp->body && ptr < resp->body + resp->length;
}

/* * ============================== EXTERNAL ============================== * */

uint16_t    extract_seqnum_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    assert(pctx && (pctx->config.socket->ai_family == AF_INET || pctx->config.socket->ai_family == AF_INET6));
    assert(icmpresp && icmpresp->overlay.header && icmpresp->overlay.header_len == get_icmphdr_size(pctx->config.socket->ai_family));

    const int   ai_family = pctx->config.socket->ai_family;

    switch (ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return ntohs(icmp4hdr->un.echo.sequence);
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return ntohs(icmp6hdr->icmp6_seq);
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

icmpresp_t  build_icmpresp(
    const pingctx_t *pctx,
    const icmpmsg_t *ref_icmpmsg,
    uint8_t *icmpresp_body,
    const size_t icmpresp_length
) {
    assert(pctx && (pctx->config.socket->ai_family));
    assert(ref_icmpmsg && (ref_icmpmsg->length >= ICMP_MIN_MESSAGE_SIZE && ref_icmpmsg->length < ICMP_MAX_MESSAGE_SIZE));
    
    const size_t    exp_icmphdr_length = get_icmphdr_size(pctx->config.socket->ai_family);

    icmpresp_t  icmpresp = {
        .body = icmpresp_body,
        .length = icmpresp_length,
        .overlay = {0},
        .timers = {{0}}
    };
        
    uint8_t   *rel_start_ptr = icmpresp.body;
    uint8_t   *rel_end_ptr = NULL;
    
    // Set HEADER
    rel_end_ptr = rel_start_ptr + exp_icmphdr_length;
    if (in_icmpmsg_bounds(&icmpresp, rel_start_ptr) && in_icmpmsg_bounds(&icmpresp, rel_end_ptr - 1)) {
        icmpresp.overlay.header = rel_start_ptr;
        icmpresp.overlay.header_len = rel_end_ptr - rel_start_ptr;
        rel_start_ptr = rel_end_ptr;
    }

    // Set PAYLOAD
    rel_end_ptr = rel_start_ptr + 0;
    if (in_icmpmsg_bounds(&icmpresp, rel_start_ptr) && in_icmpmsg_bounds(&icmpresp, rel_end_ptr - 1)) {
        icmpresp.overlay.payload = rel_start_ptr;
        rel_start_ptr = rel_end_ptr;
    }

    // Set PAYLOAD: TIMESTAMP
    rel_end_ptr = rel_start_ptr + sizeof(struct timespec);
    if (in_icmpmsg_bounds(&icmpresp, rel_start_ptr) && in_icmpmsg_bounds(&icmpresp, rel_end_ptr - 1)) {
        icmpresp.overlay.payload_timestamp = rel_start_ptr;
        rel_start_ptr = rel_end_ptr;
    }

    // Set PAYLOAD: PATTERN
    rel_end_ptr = icmpresp.body + icmpresp.length;
    if (in_icmpmsg_bounds(&icmpresp, rel_start_ptr) && in_icmpmsg_bounds(&icmpresp, rel_end_ptr - 1)) {
        icmpresp.overlay.payload_pattern = rel_start_ptr;
        rel_start_ptr = rel_end_ptr;
    }

    return icmpresp;
}

void    validate_icmpresp(const pingctx_t *pctx, const icmpmsg_t *ref_icmpmsg, icmpresp_t *icmpresp) {
    assert(pctx);
    assert(ref_icmpmsg && (ref_icmpmsg->length >= ICMP_MIN_MESSAGE_SIZE && ref_icmpmsg->length < ICMP_MAX_MESSAGE_SIZE));
    assert(icmpresp && (icmpresp->length == ref_icmpmsg->length));
    
    
    bool        has_valid_length = ref_icmpmsg->length == icmpresp->length;
    bool        has_valid_cksum = false;
    bool        has_valid_type = false;
    bool        has_valid_code = false;
    bool        has_valid_ident = false;
    bool        has_valid_seqnum = false;
    bool        has_valid_payload_timestamp = true;
    bool        has_valid_payload_pattern = true;

    if (!has_valid_length)
        return;
    
    const int   ai_family = pctx->config.socket->ai_family;
    switch(ai_family) {
        case AF_INET:
            struct icmphdr          *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            const struct icmphdr    *icmp4hdr_ref = (const struct icmphdr *)ref_icmpmsg->overlay.header;

            {
                const uint16_t  original_cksum = icmp4hdr->checksum;
                icmp4hdr->checksum = 0;
                const uint16_t  computed_cksum = compute_checksum(icmpresp->body, icmpresp->length);
                icmp4hdr->checksum = original_cksum;
                has_valid_cksum = original_cksum == computed_cksum;
            }

            has_valid_type = icmp4hdr->type == ICMP_ECHOREPLY;
            has_valid_code = icmp4hdr->code == 0;
            has_valid_ident = (icmp4hdr->un.echo.id == icmp4hdr_ref->un.echo.id);
            has_valid_seqnum = (icmp4hdr->un.echo.sequence <= icmp4hdr_ref->un.echo.sequence);
            break;
        case AF_INET6:
            struct icmp6_hdr        *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            const struct icmp6_hdr  *icmp6hdr_ref = (const struct icmp6_hdr *)ref_icmpmsg->overlay.header;

            {
                const uint16_t  original_cksum = icmp6hdr->icmp6_cksum;
                icmp6hdr->icmp6_cksum = 0;
                const uint16_t  computed_cksum = compute_checksum(icmpresp->body, icmpresp->length);
                icmp6hdr->icmp6_cksum = original_cksum;
                has_valid_cksum = original_cksum == computed_cksum;
            }

            has_valid_type = icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY;
            has_valid_code = icmp6hdr->icmp6_code == 0;
            has_valid_ident = (icmp6hdr->icmp6_id == icmp6hdr_ref->icmp6_id);
            has_valid_seqnum = (icmp6hdr->icmp6_seq <= icmp6hdr_ref->icmp6_seq);
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }

    if (icmpresp->overlay.payload_timestamp) {
        const struct timespec   *send_timespec = (const struct timespec *)icmpresp->overlay.payload_timestamp;
        const struct timespec   now_timespec = timespec_now();
        has_valid_payload_timestamp = timespec_cmp(*send_timespec, pctx->state.timers.start_time) >= 0 && timespec_cmp(*send_timespec, now_timespec) <= 0;
    }

    if (ref_icmpmsg->overlay.payload_pattern && icmpresp->overlay.payload_pattern) {
        const uint8_t   *endptr = ref_icmpmsg->buffer + ref_icmpmsg->length;
        const size_t    payload_length = endptr - ref_icmpmsg->overlay.payload_pattern;
        has_valid_payload_pattern = memcmp(ref_icmpmsg->overlay.payload_pattern, icmpresp->overlay.payload_pattern, payload_length) == 0;
    }

    // printf(
    //     "Validation results: cksum=%s, type=%s, code=%s, ident=%s, seqnum=%s, payload_timestamp=%s, payload_pattern=%s\n",
    //     has_valid_cksum ? "valid" : "invalid",
    //     has_valid_type ? "valid" : "invalid",
    //     has_valid_code ? "valid" : "invalid",
    //     has_valid_ident ? "valid" : "invalid",
    //     has_valid_seqnum ? "valid" : "invalid",
    //     has_valid_payload_timestamp ? "valid" : "invalid",
    //     has_valid_payload_pattern ? "valid" : "invalid"
    // );

    if (has_valid_cksum && has_valid_type && has_valid_code && has_valid_ident && has_valid_seqnum && has_valid_payload_timestamp && has_valid_payload_pattern)
        icmpresp->state.is_valid = true;
}