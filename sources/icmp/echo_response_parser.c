/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   echo_response_parser.c                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/31 12:38:52 by nplieger          #+#    #+#             */
/*   Updated: 2026/02/12 21:50:34 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

static size_t   get_iphdr_size(const int ai_family) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);

    switch (ai_family) {
        case AF_INET:
            return IP4_HEADER_SIZE;
        case AF_INET6:
            return IP6_HEADER_SIZE;
        default:
            errno = EAFNOSUPPORT;
            return 0;
    }
}

/** @note Sometimes the local ip stack responds including the IP header. So we strip it when possible as it isn't needed. */
static uint8_t  *strip_iphdr(uint8_t *recv_buf, size_t *recv_bytes, const int ai_family, const size_t expected_icmp_msg_len) {
    assert(recv_buf && recv_bytes);
    assert(ai_family == AF_INET || ai_family == AF_INET6);

    uint8_t         *icmp_msg = recv_buf;
    const size_t    iphdr_size = get_iphdr_size(ai_family);

    if (*recv_bytes < expected_icmp_msg_len)
        return NULL;

    const bool      has_iphdr = *recv_bytes == expected_icmp_msg_len + iphdr_size;
    const bool      has_valid_length = *recv_bytes == expected_icmp_msg_len || has_iphdr;

    if (!has_valid_length)
        return NULL;
    else if (has_iphdr) {
        *recv_bytes -= iphdr_size;
        icmp_msg += iphdr_size;
    }

    return icmp_msg;
}

/* Validate ICMP request */

static bool  validate_icmp_echo_response(
    const pingctx_t *pctx,
    const uint8_t *icmp_msg,
    const size_t recv_bytes,
    const icmpmsg_t *icmpmsg_bldr
) {
    assert(pctx);
    assert(icmp_msg);
    assert(icmpmsg_bldr);

    icmphdr_t   *assumed_icmphdr = (icmphdr_t *)icmp_msg;
    uint16_t    original_cksum, computed_cksum;
    bool        has_valid_cksum, has_valid_type, has_valid_code, has_valid_ident, has_valid_seqnum;

    // ICMP message length.
    if (recv_bytes != icmpmsg_bldr->message_len)
        return false;

    switch(pctx->socket->ai_family) {
        case AF_INET:
            // Checksum
            original_cksum = assumed_icmphdr->v4.checksum;
            assumed_icmphdr->v4.checksum = 0;
            computed_cksum = compute_checksum(icmp_msg, recv_bytes);
            assumed_icmphdr->v4.checksum = original_cksum;
            has_valid_cksum = (computed_cksum == original_cksum);
            // Type
            has_valid_type = (assumed_icmphdr->v4.type == ICMP_ECHOREPLY);
            // Code
            has_valid_code = (assumed_icmphdr->v6.icmp6_code == 0);
            // Ident
            has_valid_ident = (assumed_icmphdr->v4.un.echo.id == htons(pctx->config.ident));
            // Sequence number
            has_valid_seqnum = (assumed_icmphdr->v4.un.echo.sequence == icmpmsg_bldr->data.header.v4.un.echo.sequence);
            break;
        case AF_INET6:
            // Checksum
            /*
            *   We do not verify the cksum as the kernel should have already verified it for us or dropped the packet.
            *   It does as we are using `IPPROTO_ICMPV6` protocol as specified here: https://datatracker.ietf.org/doc/html/rfc3542#section-3.1.
            */
           has_valid_cksum = true;
            // Type
            has_valid_type = (assumed_icmphdr->v6.icmp6_type == ICMP6_ECHO_REPLY);
            // Code
            has_valid_code = (assumed_icmphdr->v6.icmp6_code == 0);
            // Ident
            has_valid_ident = (assumed_icmphdr->v6.icmp6_id == htons(pctx->config.ident));
            // Sequence number
            has_valid_seqnum = (assumed_icmphdr->v6.icmp6_seq == icmpmsg_bldr->data.header.v6.icmp6_seq);
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }

    printf("has_valid_cksum: %d (original_cksum: %d, computed_cksum: %d)\n", has_valid_cksum, original_cksum, computed_cksum);
    printf("has_valid_type: %d\n", has_valid_type);
    printf("has_valid_code: %d\n", has_valid_code);
    printf("has_valid_ident: %d\n", has_valid_ident);
    printf("has_valid_seqnum: %d\n", has_valid_seqnum);

    return has_valid_cksum && has_valid_type && has_valid_code && has_valid_ident && has_valid_seqnum;
}

// TODO: tmp
static void put_icmp_msg(uint8_t *icmp_msg, size_t icmp_msg_len) {
    printf("Received ICMP msg (len=%zu):\n", icmp_msg_len);
    for (size_t i = 0; i < icmp_msg_len; ++i)
        printf("%02x ", (unsigned char)icmp_msg[i]);
    printf("\n");
}
/* * ============================== EXTERNAL ============================== * */

exit_codes_t    parse_icmp_echo_response(const pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr) {
    assert(pctx);

    uint8_t         recvmsg_buffer[ICMP_MAX_MESSAGE_SIZE] = {0};
    uint8_t         ctrlmsg_buffer[ICMP_MSG_CONTROL_SIZE] = {0};
    struct msghdr   msg = {
        .msg_name = (struct sockaddr*)&pctx->dest.addr,
        .msg_namelen = pctx->dest.addrlen,
        .msg_iov = &(struct iovec){
            .iov_base = (void*)recvmsg_buffer,
            .iov_len = sizeof(recvmsg_buffer),
        },
        .msg_iovlen = 1,
        .msg_control = ctrlmsg_buffer,
        .msg_controllen = sizeof(ctrlmsg_buffer),
        .msg_flags = 0,
    };

    uint8_t *icmp_msg = NULL;
    size_t  recv_bytes = 0;

    {
        const ssize_t   recv_bytes_or_error = recvmsg(pctx->socket->fd, &msg, 0); // TODO: flags
        if (recv_bytes_or_error < 0)
            return EC_ERROR;
        recv_bytes = recv_bytes_or_error;
    }

    icmp_msg = strip_iphdr(recvmsg_buffer, &recv_bytes, pctx->socket->ai_family, icmpmsg_bldr->message_len);
    if (!icmp_msg)
        return EC_ERROR;

    put_icmp_msg(icmp_msg, recv_bytes);

    return validate_icmp_echo_response(pctx, icmp_msg, recv_bytes, icmpmsg_bldr) ? EC_SUCCESS : EC_NO_REPLY;
}