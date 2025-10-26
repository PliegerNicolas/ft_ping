/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 18:10:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/26 02:12:02 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== SIGNALS ============================== * */

volatile sig_atomic_t   ping_stop = false;

void    sigint_handler(int sig) {
    (void)sig;
    ping_stop = true;
}

/* * =============================== STATIC =============================== * */

static inline bool  enough_probes_sent(const pingctx_t *pctx) {
    assert(pctx);
    return pctx && pctx->config.max_probes && (pctx->probes.sent >= pctx->config.max_probes);
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_run(pingctx_t *pctx, int *last_errno) {
    assert(pctx && last_errno);

    if (!pctx || !last_errno)
        return EC_ERROR;

    icmp_message_t  icmp_msg = {0};

    ping_stop = false;
    signal(SIGINT, sigint_handler);
    while(!ping_stop) {
        if (enough_probes_sent(pctx))
            break;

        if (compose_icmp_echo_message(pctx, &icmp_msg) < 0) {
            *last_errno = errno;
            break;
        }

        ssize_t sent_bytes = sendto(
            pctx->socket->fd,
            icmp_msg.msg,
            icmp_msg.msglen,
            0,
            (struct sockaddr*)&pctx->dest.addr,
            pctx->dest.addrlen
        );

        printf("Bytes prepared: %ld, sent: %ld\n", icmp_msg.msglen, sent_bytes);

        char    tmpbuff[2048] = {0};
        struct sockaddr_in  src_addr;
        socklen_t           addrlen = sizeof(src_addr);
        ssize_t recv_bytes = recvfrom(
            pctx->socket->fd,
            tmpbuff,
            sizeof(tmpbuff),
            0,
            (struct sockaddr*)&src_addr,
            &addrlen
        );

        printf("Received %ld bytes\n", recv_bytes);

        // printf("Simulating probe sent...\n");
        pctx->probes.sent +=1;
        sleep(1);
    }
    signal(SIGINT, SIG_DFL);

    (void)last_errno;
    return EC_SUCCESS;
}
