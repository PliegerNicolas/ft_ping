/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/15 18:39:22 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 21:11:39 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static bool map_request_ops(const sock_t *socket, req_t *request) {
    ASSERT_SOCKET(socket);
    assert(request);

    switch(socket->ai_family) {
        case AF_INET:
            request->ops.clear = clear_request;
            request->ops.init = init_icmpV4_request;
            request->ops.upsert = upsert_icmpV4_request;
            request->ops.send = send_request;
            request->ops.parse_icmphdr = parse_icmpV4_hdr;
            return true;
        case AF_INET6:
            request->ops.clear = clear_request;
            request->ops.init = init_icmpV6_request;
            request->ops.upsert = upsert_icmpV6_request;
            request->ops.send = send_request;
            request->ops.parse_icmphdr = parse_icmpV6_hdr;
            return true;
        default:
            assert(0 && "Unexpected socket ai_family.");
            errno = EAFNOSUPPORT;
            return false;
    }
}

static size_t   calc_icmp_msg_length(const sock_t *socket, const pingctx_t *pctx) {
    ASSERT_SOCKET(socket);
    ASSERT_PCTX(pctx);

    size_t  icmp_hdr_length = 0;
    size_t  icmp_payload_length = 0;

    switch(socket->ai_family) { // This could be simplified to a single assigment as ICMPHDR and ICMP6_HDR have the same size (8 bytes).
        case AF_INET:
            icmp_hdr_length = sizeof(struct icmphdr);
            break;
        case AF_INET6:
            icmp_hdr_length = sizeof(struct icmp6_hdr);
            break;
        default:
            assert(0 && "Unexpected socket ai_family.");
            errno = EAFNOSUPPORT;
            break;
    }

    if (icmp_hdr_length == 0 || icmp_hdr_length > ICMP_MAX_MESSAGE_SIZE)
        return 0;

    icmp_payload_length = MIN(pctx->config.params.icmp_payload_size, ICMP_MAX_MESSAGE_SIZE - icmp_hdr_length);

    return icmp_hdr_length + icmp_payload_length;
}

/* * ============================== EXTERNAL ============================== * */

req_t   *del_request(req_t *req) {
    ASSERT_BASE_REQUEST(req);

    if (req->buffer)
        free(req->buffer);
    req->buffer = NULL;
    req->buffer_length = 0;

    memset(req, 0, sizeof(*req));
    return req;
}

req_t   new_request(const sock_t *socket, const pingctx_t *pctx) {
    ASSERT_SOCKET(socket);
    ASSERT_PCTX(pctx);

    req_t   request = {0};

    if (!map_request_ops(socket, &request))
        return *del_request(&request);
    
    const size_t    target_icmp_msg_length = calc_icmp_msg_length(socket, pctx);
    if (target_icmp_msg_length == 0)
        return *del_request(&request);

    request.buffer = malloc(target_icmp_msg_length * sizeof(*request.buffer));
    if (!request.buffer)
        return (errno = ENOMEM), *del_request(&request);
    request.buffer_length = target_icmp_msg_length;

    ASSERT_BASE_REQUEST(&request);
    return request;
}
