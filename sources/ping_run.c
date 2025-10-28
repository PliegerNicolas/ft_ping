/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 18:10:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/28 07:39:04 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== SIGNALS ============================== * */

volatile sig_atomic_t   is_probing = false;

void    sigint_handler(int sig) {
    (void)sig;
    is_probing = false;
}

/* * =============================== STATIC =============================== * */

static inline bool  enough_probes_sent(const pingctx_t *pctx) {
    assert(pctx);
    return pctx && pctx->config.max_probes && (pctx->probes.sent >= pctx->config.max_probes);
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_run(pingctx_t *pctx, int *last_errno) {
    assert(pctx && last_errno);
    assert(pctx->socket->fd >= 0 && is_addrinfo_icmp_capable(pctx->socket->ai_family, pctx->socket->ai_socktype, pctx->socket->ai_protocol));

    icmp_echo_msg_builder_t echo_bldr;
    init_icmp_echo_message_builder(&echo_bldr, 54);

    echo_bldr.upsert_padding(&echo_bldr, pctx->config.hex_pattern);

    printf("%d\n", pctx->config.max_probes);

    is_probing = true;
    while (is_probing) {
        if (enough_probes_sent(pctx))
            break;

        if (echo_bldr.upsert_header(&echo_bldr, pctx->socket->ai_family, pctx->config.ident) < 0)
            return *last_errno = errno, -1;
        if (echo_bldr.upsert_timestamp(&echo_bldr) < 0)
            return *last_errno = errno, -1;
        if (echo_bldr.upsert_cksum(&echo_bldr, pctx->socket->ai_family) < 0)
            return *last_errno = errno, -1;

        for (size_t i = 0; i < echo_bldr.message_len; i++)
            printf("%02X ", echo_bldr.message[i]);
        printf("\n");

        pctx->probes.sent += 1;
        printf("ping...\n");
        sleep(1); // tmp
    }

    return EC_SUCCESS;
    // if (!pctx || !last_errno)
    //     return EC_ERROR;

    // icmp_message_t  icmp_msg = {0};

    // ping_stop = false;
    // signal(SIGINT, sigint_handler);
    // while(!ping_stop) {
    //     if (enough_probes_sent(pctx))
    //         break;


    //     if (compose_icmp_echo_message(pctx, &icmp_msg) < 0) {
    //         *last_errno = errno;
    //         break;
    //     }

        


    //     // ssize_t sent_bytes = sendto(
    //     //     pctx->socket->fd,
    //     //     icmp_msg.msg,
    //     //     icmp_msg.msglen,
    //     //     0,
    //     //     (struct sockaddr*)&pctx->dest.addr,
    //     //     pctx->dest.addrlen
    //     // );

    //     // printf("Bytes prepared: %ld, sent: %ld\n", icmp_msg.msglen, sent_bytes);

    //     // char    tmpbuff[2048] = {0};
    //     // struct sockaddr_in  src_addr;
    //     // socklen_t           addrlen = sizeof(src_addr);
    //     // ssize_t recv_bytes = recvfrom(
    //     //     pctx->socket->fd,
    //     //     tmpbuff,
    //     //     sizeof(tmpbuff),
    //     //     0,
    //     //     (struct sockaddr*)&src_addr,
    //     //     &addrlen
    //     // );

    //     // printf("Received %ld bytes\n", recv_bytes);

    //     // // printf("Simulating probe sent...\n");
    //     // pctx->probes.sent +=1;
    //     // sleep(1);
    // }
    // signal(SIGINT, SIG_DFL);

    // (void)last_errno;
    // return EC_SUCCESS;
}
