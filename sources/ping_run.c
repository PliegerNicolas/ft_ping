/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/30 00:28:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/02/12 23:57:20 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static inline bool  send_icmp_msg(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr) {
    const ssize_t   sent_bytes = sendto(
        pctx->socket->fd,
        icmpmsg_bldr->message,
        icmpmsg_bldr->message_len,
        0,
        (struct sockaddr*)&pctx->dest.addr,
        pctx->dest.addrlen
    );

    if (sent_bytes < 0)
        return false;

    pctx->probes.sent += 1;
    return true;
}

static inline bool  poll_data_on_socket(const int poll_revents) {
    return (poll_revents & (POLLIN | POLLERR));
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_probe_loop(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr) {
    assert(pctx);
    assert(icmpmsg_bldr);

    struct pollfd   pollset = {
        .fd = pctx->socket->fd,
        .events = POLLIN,
        .revents = 0,
    };
    
    put_ping_request_line(pctx);
    
    // send ICMP request
    if (!send_icmp_msg(pctx, icmpmsg_bldr))
        return EC_ERROR;
    pctx->stats.last_sent_probe_time = now();
    
    while(42) {     
        const int   linger_until = ping_linger_time_left_ms(pctx);

        // Failure conditions.
        if (ping_timed_out(pctx) || linger_until <= 0)
            return pctx->probes.timed_out += 1, EC_NO_REPLY;

        // Success conditions.
        if (enough_probes_sent(pctx))
            return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;
        if (probing_stopped_manually())
            return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;

        if (poll(&pollset, 1, linger_until) < 0) {
            if (errno == EINTR) { // We have to do this because we have a custom SIGINT handler.
                g_stop_probing = true;
            } else {
                return pctx->probes.failed += 1, EC_ERROR;
            }
        }
        if (!poll_data_on_socket(pollset.revents))
            continue;

        switch (parse_icmp_echo_response(pctx, icmpmsg_bldr)) {
            case EC_SUCCESS:
                return pctx->probes.received += 1, EC_SUCCESS;
            case EC_NO_REPLY:
                continue;
            default: // Including EC_ERROR.
                return pctx->probes.failed += 1, EC_ERROR;
        }
    }
}

/**
* 1: type
* 2: code
* 3-4: checksum
* 5-6: identifier
* 7-8: sequence number
*/

exit_codes_t    ping_main_loop(pingctx_t *pctx, icmpmsg_t *icmpmsg_bldr) {
    assert(pctx);
    assert(icmpmsg_bldr);

    pctx->stats.start_time = now();
    signal(SIGINT, sigint_handler);
    while(42) {
        if (enough_probes_sent(pctx) || ping_timed_out(pctx) || probing_stopped_manually())
            return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;

        upsert_icmp_echo_request_builder(icmpmsg_bldr, pctx);

        (void)ping_probe_loop(pctx, icmpmsg_bldr);

        printf("==== Waiting before sending next probe... ====\n");
        sleep(1);
    }
    signal(SIGINT, SIG_DFL);

    return EC_SUCCESS;
}

exit_codes_t    ping_run(pingctx_t *pctx) {
    assert(pctx);

    icmpmsg_t  icmpmsg_bldr = {0};

    init_icmp_echo_request_builder(&icmpmsg_bldr, pctx);
    return ping_main_loop(pctx, &icmpmsg_bldr);
}

// exit_codes_t    ping_run(pingctx_t *pctx) {
//     struct timespec   ping_start
    
    
//     // ping_start = now();
//     // signal(SIGINT, sigint_handler);
//     // while(42) {
        
//     // }
//     // signal(SIGINT, SIG_DFL);
// }

// static inline bool  enough_probes_sent(const pingctx_t *pctx) {
//     return !pctx || (pctx->config.max_probes && (pctx->probes.sent >= pctx->config.max_probes));
// }

/* * ============================== EXTERNAL ============================== * */

// exit_codes_t    ping_run(pingctx_t *pctx) {
//     icmp_echo_req_builder_t echo_bldr = {0};
//     struct pollfd           pollset = {0};
//     struct timespec         ping_start;

//     pollset.fd = pctx->socket->fd;
//     pollset.events = POLLIN;
//     pollset.revents = 0;

//     // Generate base ICMP packet.
//     init_icmp_echo_request_builder(&echo_bldr, pctx);

//     printf("Starting ping loop...\n");

//     ping_start = now();
//     signal(SIGINT, sigint_handler);
//     while(42) {
//         if (enough_probes_sent(pctx) || ping_timed_out(pctx, &ping_start) || probing_stopped_manually()) {
//             printf("timed out, lingered or exit manually...\n");
//             return pctx->probes.received > 0 ? EC_SUCCESS : EC_NO_REPLY;
//         }
        
//         if (!upsert_icmp_echo_request(&echo_bldr, pctx))
//             return EC_ERROR;

//         printf("==================================\n");
//         printf("Sending new probe...\n");
//         printf("==================================\n");

//         if (!send_probe(&echo_bldr, pctx))
//             return EC_ERROR;

//         printf("Sent ICMP message (len=%zu):\n", echo_bldr.message_len);
//         for (size_t i = 0; i < echo_bldr.message_len; ++i)
//             printf("%02x ", (unsigned char)echo_bldr.message[i]);
//         printf("\n");
//         printf("cksum: %d, code: %d, ident: %d, seq_num: %d, type: %d\n",
//             htons(echo_bldr.header.v4.checksum),
//             echo_bldr.header.v4.code,
//             htons(echo_bldr.header.v4.un.echo.id),
//             htons(echo_bldr.header.v4.un.echo.sequence),
//             echo_bldr.header.v4.type
//         );
//         printf("\n");

//         printf("Receiving probe responses...\n");
//         printf("--------------------------\n");

//         // ===========================
//         // TMP
//         // printf("Sent ICMP Echo Request (len=%zu):\n", echo_bldr.message_len);
//         // for (size_t i = 0; i < echo_bldr.message_len; ++i)
//         //     printf("%02x ", (unsigned char)echo_bldr.message[i]);
//         // printf("\n");
//         // 1: type
//         // 2: code
//         // 3-4: checksum
//         // 5-6: identifier
//         // 7-8: sequence number
//         // ...
//         // ===========================

//         (void)await_probe_response(&pollset, pctx, &echo_bldr, &ping_start);

//         printf("Waiting before sending the next probe...\n");
//         sleep(3);
//         // if (enough_probes_sent(pctx))
//         //     break;
//         // if (ping_timed_out(pctx, &ping_start))
//         //     break; // todo: failure if no response at all ?
        
//         // if (!upsert_icmp_echo_request(&echo_bldr, pctx))
//         //     return EC_ERROR;

//         // printf("===========================\n");
//         // if (send_probe(&echo_bldr, pctx) != EC_SUCCESS)
//         //     return EC_ERROR;
//         // // (void)await_probe_response(&pollset, pctx, echo_bldr.message_len);
//         // if (await_probe_response(&pollset, pctx, echo_bldr.message_len) == EC_SUCCESS)
//         //     printf("Got a definitive response. Let's perform the next ping request...\n");
//         // else
//         //     printf("Probably a timeout\n");

//         // sleep(1);
//     }
//     signal(SIGINT, SIG_DFL);
    
//     return EXIT_SUCCESS;
// }


























// static exit_codes_t ping_probe_recv(const pingctx_t *pctx, const icmp_echo_req_builder_t *echo_bldr, int *last_errno) {
//     assert(pctx && echo_bldr && last_errno);

//     struct pollfd   pollset = {
//         .fd = pctx->socket->fd,
//         .events = POLLIN,
//         .revents = 0,
//     };

//     // uint8_t addr_buffer[128];
//     // uint8_t data_buffer[4096];
//     // uint8_t ctrl_buffer[256];

//     // struct iovec    iov = {
//     //     .iov_base = data_buffer,
//     //     .iov_len  = sizeof(data_buffer),
//     // };

//     // struct msghdr   msg = {
//     //     .msg_name       = addr_buffer,
//     //     .msg_namelen    = sizeof(addr_buffer),
//     //     .msg_iov        = &iov,
//     //     .msg_iovlen     = 1,
//     //     .msg_control    = ctrl_buffer,
//     //     .msg_controllen = sizeof(ctrl_buffer),
//     // };

//     while(42) {
//         // Calc timeout dynamically
//         const int   timeout = 1000;

//         /* Data retrieval strategy */
//         if (poll(&pollset, 1, timeout) < 0) // TODO: define timeout dynamically.
//             return EC_ERROR;
//         if (!poll_data_on_socket(pollset.revents))
//             continue;

//         // Parse reply
//         // Validate reply.

//         printf("Message reply...\n");
//         sleep(1);
//     }
// }

// /* * ============================== EXTERNAL ============================== * */

// exit_codes_t    ping_run(pingctx_t *pctx, int *last_errno) {
//     assert(pctx && last_errno);
//     assert(pctx->socket->fd >= 0 && is_addrinfo_icmp_capable(pctx->socket->ai_family, pctx->socket->ai_socktype, pctx->socket->ai_protocol));

//     icmp_echo_req_builder_t echo_bldr;
//     init_echo_request(&echo_bldr, pctx);

//     // TODO: handle signals for clean exit and prevent memory leaks.
//     while(42) {
//         /* End conditions */
//         if (enough_probes_sent(pctx))
//             break;

//         if (upsert_echo_request(&echo_bldr, pctx) < 0)
//             return *last_errno = errno, EC_ERROR;

//         if (ping_probe_send(pctx, &echo_bldr) < 0)
//             return *last_errno = errno, EC_ERROR;

//         const exit_codes_t  exit_code = ping_probe_recv(pctx, &echo_bldr, last_errno);
//         if (exit_code != EC_SUCCESS)
//             return exit_code;
//     }

//     return EC_SUCCESS;
//     // icmp_echo_req_builder_t echo_bldr;
//     // struct pollfd           pollset = {
//     //     .fd = pctx->socket->fd,
//     //     .events = POLLIN,
//     //     .revents = 0,
//     // };

//     // char addrbuf[128];
//     // char ans_data[4096];
//     // struct iovec    iov = {
//     //     .iov_base = ans_data,
//     //     .iov_len = sizeof(ans_data),
//     // };
//     // struct msghdr   resp_msg = {
//     //     .msg_name = addrbuf,
//     //     .msg_namelen = sizeof(addrbuf),
//     //     .msg_iov = &iov,
//     //     .msg_iovlen = 1,
//     //     .msg_control = NULL,
//     //     .msg_controllen = 0,
//     //     .msg_flags = 0,
//     // };
    
//     // printf("preload: %d\n", pctx->config.preload);

//     // init_echo_request(&echo_bldr, pctx);

//     // // signal(SIGINT, sigint_handler);
//     // is_probing = true;
//     // while (is_probing) {
//     //     /* End conditions */
//     //     if (enough_probes_sent(pctx))
//     //         break;
        
//     //     /* Compose and send ICMP echo message. */
//     //     if (upsert_echo_request(&echo_bldr, pctx) < 0)
//     //         return *last_errno = errno, EC_ERROR;
//     //     if (sendto(pctx->socket->fd, echo_bldr.message, echo_bldr.message_len, 0, (struct sockaddr*)&pctx->dest.addr, pctx->dest.addrlen) < 0)
//     //         return *last_errno = errno, EC_ERROR;

//     //     /* Wait for a valid response */
//     //     while(is_probing) {
//     //         printf("Waiting for the expected response.\n");

//     //         /* Data retrieval strategy */
//     //         if (poll(&pollset, 1, 0) < 0) // TODO: define timeout dynamically.
//     //             return EC_ERROR;
//     //         if ((pollset.revents & (POLLIN | POLLERR)) == 0)
//     //             continue;
            
//     //         const ssize_t   recv_bytes = recvmsg(pctx->socket->fd, &resp_msg, 0);
//     //         if (recv_bytes < 0) {
//     //             // Read error queue or give up ?
//     //         }

//     //         printf("Received %ld bytes.\n", recv_bytes);
//     //         printf("%s\n", ans_data);

//     //         // Read the msg.
//     //         // Decode it.
//     //         // Ignore if we're not the target.

//     //         // ...
//     //         sleep(1);
//     //     }
        
//     //     printf("Received a response.\n");
//     //     sleep(1);
//     // }
//     // // signal(SIGINT, SIG_DFL);

//     // return EC_SUCCESS;
// }
