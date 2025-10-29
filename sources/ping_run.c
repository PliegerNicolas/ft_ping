/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 18:10:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/29 22:04:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* Conditions */

static inline bool  enough_probes_sent(const pingctx_t *pctx) {
    assert(pctx);
    return pctx && pctx->config.max_probes && (pctx->probes.sent >= pctx->config.max_probes);
}

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN | POLLERR));
}

/** ICMP echo message */

static void init_echo_message(icmp_echo_msg_builder_t *echo_bldr, const pingctx_t *pctx) {
    assert(echo_bldr && pctx);

    init_icmp_echo_message_builder(echo_bldr, pctx->config.payload_size);
    // Padding is set at start. It assumes the structure of the message buffer won't change, only it's contents.
    echo_bldr->upsert_padding(echo_bldr, pctx->config.hex_pattern);
}

static int  upsert_echo_message(icmp_echo_msg_builder_t *echo_bldr, const pingctx_t *pctx) {
    assert(echo_bldr && pctx);

    // Assumes padding is already set.
    if (echo_bldr->upsert_header(echo_bldr, pctx->socket->ai_family, pctx->config.ident) < 0)
        return -1;
    if (echo_bldr->upsert_timestamp(echo_bldr) < 0)
        return -1;
    if (echo_bldr->upsert_cksum(echo_bldr, pctx->socket->ai_family) < 0)
        return -1;
    return 0;
}


/* Probes */

static int  ping_probe_send(const pingctx_t *pctx, icmp_echo_msg_builder_t *echo_bldr) {
    assert(pctx && echo_bldr);

    /* Send ICMP message */
    if (sendto(pctx->socket->fd, echo_bldr->message, echo_bldr->message_len, 0, (struct sockaddr*)&pctx->dest.addr, pctx->dest.addrlen) < 0)
        return -1;
    return 0;
}

static exit_codes_t ping_probe_recv(const pingctx_t *pctx, const icmp_echo_msg_builder_t *echo_bldr, int *last_errno) {
    assert(pctx && echo_bldr && last_errno);

    struct pollfd   pollset = {
        .fd = pctx->socket->fd,
        .events = POLLIN,
        .revents = 0,
    };

    // uint8_t addr_buffer[128];
    // uint8_t data_buffer[4096];
    // uint8_t ctrl_buffer[256];

    // struct iovec    iov = {
    //     .iov_base = data_buffer,
    //     .iov_len  = sizeof(data_buffer),
    // };

    // struct msghdr   msg = {
    //     .msg_name       = addr_buffer,
    //     .msg_namelen    = sizeof(addr_buffer),
    //     .msg_iov        = &iov,
    //     .msg_iovlen     = 1,
    //     .msg_control    = ctrl_buffer,
    //     .msg_controllen = sizeof(ctrl_buffer),
    // };

    while(42) {
        // Calc timeout dynamically
        const int   timeout = 1000;

        /* Data retrieval strategy */
        if (poll(&pollset, 1, timeout) < 0) // TODO: define timeout dynamically.
            return EC_ERROR;
        if (!poll_data_on_socket(pollset.revents))
            continue;

        // Parse reply
        // Validate reply.

        printf("Message reply...\n");
        sleep(1);
    }
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_run(pingctx_t *pctx, int *last_errno) {
    assert(pctx && last_errno);
    assert(pctx->socket->fd >= 0 && is_addrinfo_icmp_capable(pctx->socket->ai_family, pctx->socket->ai_socktype, pctx->socket->ai_protocol));

    icmp_echo_msg_builder_t echo_bldr;
    init_echo_message(&echo_bldr, pctx);

    // TODO: handle signals for clean exit and prevent memory leaks.
    while(42) {
        /* End conditions */
        if (enough_probes_sent(pctx))
            break;

        if (upsert_echo_message(&echo_bldr, pctx) < 0)
            return *last_errno = errno, EC_ERROR;

        if (ping_probe_send(pctx, &echo_bldr) < 0)
            return *last_errno = errno, EC_ERROR;

        const exit_codes_t  exit_code = ping_probe_recv(pctx, &echo_bldr, last_errno);
        if (exit_code != EC_SUCCESS)
            return exit_code;
    }

    return EC_SUCCESS;
    // icmp_echo_msg_builder_t echo_bldr;
    // struct pollfd           pollset = {
    //     .fd = pctx->socket->fd,
    //     .events = POLLIN,
    //     .revents = 0,
    // };

    // char addrbuf[128];
    // char ans_data[4096];
    // struct iovec    iov = {
    //     .iov_base = ans_data,
    //     .iov_len = sizeof(ans_data),
    // };
    // struct msghdr   resp_msg = {
    //     .msg_name = addrbuf,
    //     .msg_namelen = sizeof(addrbuf),
    //     .msg_iov = &iov,
    //     .msg_iovlen = 1,
    //     .msg_control = NULL,
    //     .msg_controllen = 0,
    //     .msg_flags = 0,
    // };
    
    // printf("preload: %d\n", pctx->config.preload);

    // init_echo_message(&echo_bldr, pctx);

    // // signal(SIGINT, sigint_handler);
    // is_probing = true;
    // while (is_probing) {
    //     /* End conditions */
    //     if (enough_probes_sent(pctx))
    //         break;
        
    //     /* Compose and send ICMP echo message. */
    //     if (upsert_echo_message(&echo_bldr, pctx) < 0)
    //         return *last_errno = errno, EC_ERROR;
    //     if (sendto(pctx->socket->fd, echo_bldr.message, echo_bldr.message_len, 0, (struct sockaddr*)&pctx->dest.addr, pctx->dest.addrlen) < 0)
    //         return *last_errno = errno, EC_ERROR;

    //     /* Wait for a valid response */
    //     while(is_probing) {
    //         printf("Waiting for the expected response.\n");

    //         /* Data retrieval strategy */
    //         if (poll(&pollset, 1, 0) < 0) // TODO: define timeout dynamically.
    //             return EC_ERROR;
    //         if ((pollset.revents & (POLLIN | POLLERR)) == 0)
    //             continue;
            
    //         const ssize_t   recv_bytes = recvmsg(pctx->socket->fd, &resp_msg, 0);
    //         if (recv_bytes < 0) {
    //             // Read error queue or give up ?
    //         }

    //         printf("Received %ld bytes.\n", recv_bytes);
    //         printf("%s\n", ans_data);

    //         // Read the msg.
    //         // Decode it.
    //         // Ignore if we're not the target.

    //         // ...
    //         sleep(1);
    //     }
        
    //     printf("Received a response.\n");
    //     sleep(1);
    // }
    // // signal(SIGINT, SIG_DFL);

    // return EC_SUCCESS;
}
