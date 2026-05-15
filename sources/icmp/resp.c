/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   resp.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/06 08:21:53 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 18:35:36 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"
#include "ping.h"


/* * =============================== STATIC =============================== * */

static inline bool  in_icmpmsg_bounds(const icmpresp_t *resp, const uint8_t *ptr) {
    assert(resp && resp->body && resp->length >= ICMP_MIN_MESSAGE_SIZE && resp->length <= ICMP_MAX_MESSAGE_SIZE);
    return ptr && ptr >= resp->body && ptr < resp->body + resp->length;
}

/* * ============================== EXTERNAL ============================== * */

/* UTILS */

uint16_t    extract_icmp_seqnum_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_authentic && icmpresp->state.is_well_formed);

    switch (pctx->config.socket->ai_family) {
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

uint16_t    extract_icmp_ident_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_authentic && icmpresp->state.is_well_formed);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return ntohs(icmp4hdr->un.echo.id);
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return ntohs(icmp6hdr->icmp6_id);
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

uint8_t extract_icmp_code_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_authentic && icmpresp->state.is_well_formed);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return icmp4hdr->code;
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return icmp6hdr->icmp6_code;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

uint8_t extract_icmp_type_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_authentic && icmpresp->state.is_well_formed);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return icmp4hdr->type;
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return icmp6hdr->icmp6_type;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

bool    is_echo_reply(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_well_formed && icmpresp->state.is_authentic);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return icmp4hdr->type == ICMP_ECHOREPLY && icmp4hdr->code == 0;
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY && icmp6hdr->icmp6_code == 0;
        default:
            errno = EAFNOSUPPORT;
            return false;
    }
}

bool    is_unsolicited_reply(const pingctx_t *pctx, const icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPRESP(icmpresp);
    assert(icmpresp->state.is_well_formed && icmpresp->state.is_authentic);

    switch (pctx->config.socket->ai_family) {
        case AF_INET:
            struct icmphdr  *icmp4hdr = (struct icmphdr *)icmpresp->overlay.header;
            return icmp4hdr->type == ICMP_ECHO;
        case AF_INET6:
            struct icmp6_hdr  *icmp6hdr = (struct icmp6_hdr *)icmpresp->overlay.header;
            return icmp6hdr->icmp6_type == ICMP6_ECHO_REQUEST;
        default:
            errno = EAFNOSUPPORT;
            return false;
    }
}

/* MAIN */

icmpresp_t build_icmpresp(
    const pingctx_t *pctx,
    uint8_t *icmpresp_body,
    const size_t icmpresp_length
) {
    assert(pctx && (pctx->config.socket->ai_family));
    assert(icmpresp_body && (icmpresp_length >= ICMP_MIN_MESSAGE_SIZE && icmpresp_length <= ICMP_MAX_MESSAGE_SIZE));

    const size_t exp_icmphdr_length = infer_icmphdr_size(pctx->config.socket->ai_family);

    icmpresp_t icmpresp = {
        .body = icmpresp_body,
        .length = icmpresp_length,
        .overlay = {0},
        .timers = {{0}}
    };

    uint8_t *rel_start_ptr = icmpresp.body;
    uint8_t *rel_end_ptr = NULL;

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

//     if ( ref_icmpmsg->overlay.payload_timestamp && icmpresp->overlay.payload_timestamp) {
//         const struct timespec   *send_timespec = (const struct timespec *)icmpresp->overlay.payload_timestamp;
//         const struct timespec   now_timespec = timespec_now();
//         has_valid_payload_timestamp = timespec_cmp(*send_timespec, pctx->state.timers.start_time) >= 0 && timespec_cmp(*send_timespec, now_timespec) <= 0;
//     } else {
//         has_valid_payload_timestamp = true; // If no timestamp is present, we consider it valid as we have no basis for invalidity.
//     }

//     if (ref_icmpmsg->overlay.payload_pattern && icmpresp->overlay.payload_pattern) {
//         const uint8_t   *endptr = ref_icmpmsg->buffer + ref_icmpmsg->length;
//         const size_t    payload_length = endptr - ref_icmpmsg->overlay.payload_pattern;
//         has_valid_payload_pattern = memcmp(ref_icmpmsg->overlay.payload_pattern, icmpresp->overlay.payload_pattern, payload_length) == 0;
//     } else {
//         has_valid_payload_pattern = true; // If no pattern is present, we consider it valid as we have no basis for invalidity.
//     }

void    validate_icmpresp(const pingctx_t *pctx, const icmpmsg_t *ref_icmpmsg, icmpresp_t *icmpresp) {
    ASSERT_PCTX(pctx);
    ASSERT_ICMPMSG(ref_icmpmsg);
    ASSERT_ICMPRESP(icmpresp);

    const bool  has_valid_length = icmpresp->length >= ICMP_MIN_MESSAGE_SIZE && icmpresp->length <= ICMP_MAX_MESSAGE_SIZE;
    if (!has_valid_length)
        return;

    if (!validate_checksum(pctx, icmpresp))
        return;

    uint16_t    seqnum;
    uint16_t    ident;

    bool        is_well_formed = false;
    bool        is_authentic = false;
    bool        is_duplicate = false;

    // TODO: add destination/source address here.

    switch(pctx->config.socket->ai_family) {
        case AF_INET:
            /** @warning Not const as we temporarily modify it. But we want to preserve it's state. */
            const struct icmphdr    *icmp4hdr = (const struct icmphdr *)icmpresp->overlay.header;

            seqnum = ntohs(icmp4hdr->un.echo.sequence);
            ident = ntohs(icmp4hdr->un.echo.id);

            is_authentic = (pctx->config.params.ident == ident);
    
            if (icmp4hdr->type == ICMP_ECHOREPLY) {
                const size_t    expected_echo_reply_length = ref_icmpmsg->length;
                const uint16_t  max_seqnum = extract_icmp_seqnum_from_icmpmsg(pctx, ref_icmpmsg);

                const bool      has_expected_length = (icmpresp->length == expected_echo_reply_length);
                const bool      has_valid_seqnum = seqnum <= max_seqnum;
                const bool      has_valid_payload = true; // TODO

                is_well_formed = has_expected_length && has_valid_seqnum && has_valid_payload;
                is_duplicate = RCVD_BITMAP_BIT_ISSET(pctx->history.rcvd_bitmap, seqnum);
            } else {
                is_well_formed = (icmpresp->length >= ICMP4_MIN_ERROR_MESSAGE_SIZE && icmpresp->length < ICMP4_MAX_ERROR_MESSAGE_SIZE);
            }
                
            break;
        case AF_INET6:
            /** @warning Not const as we temporarily modify it. But we want to preserve it's state. */
            const struct icmp6_hdr  *icmp6hdr = (const struct icmp6_hdr *)icmpresp->overlay.header;

            seqnum = ntohs(icmp6hdr->icmp6_seq);
            ident = ntohs(icmp6hdr->icmp6_id);

            is_authentic = (pctx->config.params.ident == ident);

            if (icmp6hdr->icmp6_type == ICMP6_ECHO_REPLY) {
                const size_t    expected_echo_reply_length = ref_icmpmsg->length;
                const uint16_t  max_seqnum = extract_icmp_seqnum_from_icmpmsg(pctx, ref_icmpmsg);

                const bool      has_expected_length = (icmpresp->length == expected_echo_reply_length);
                const bool      has_valid_seqnum = seqnum <= max_seqnum;
                const bool      has_valid_payload = true; // TODO

                is_well_formed = has_expected_length && has_valid_seqnum && has_valid_payload;
                is_duplicate = RCVD_BITMAP_BIT_ISSET(pctx->history.rcvd_bitmap, seqnum);
            } else {
                is_well_formed = (icmpresp->length >= ICMP6_MIN_ERROR_MESSAGE_SIZE && icmpresp->length < ICMP6_MAX_ERROR_MESSAGE_SIZE);
            }

            break;
        default:
            errno = EAFNOSUPPORT;
            return;
    }

    // printf("is_well_formed=%d is_authentic=%d is_duplicate=%d\n", is_well_formed, is_authentic, is_duplicate);

    icmpresp->state.is_well_formed = is_well_formed;
    icmpresp->state.is_authentic = is_authentic;
    icmpresp->state.is_duplicate = is_duplicate;
}
