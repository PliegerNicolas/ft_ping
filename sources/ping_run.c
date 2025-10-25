/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 18:10:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 05:52:20 by nplieger         ###   ########.fr       */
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
    assert(pctx);
    assert(last_errno);

    if (!pctx || !last_errno)
        return EC_ERROR;

    icmp_message_t  icmp_msg = {0};
    compose_icmp_message(pctx, &icmp_msg, last_errno);

    for (size_t i = 0; i < icmp_msg.msglen; i++)
        printf("%02X ", icmp_msg.msg[i]);
    printf("\n");

    ping_stop = false;
    signal(SIGINT, sigint_handler);
    while(!ping_stop) {
        if (enough_probes_sent(pctx))
            break;

        printf("Simulating probe sent...\n");
        pctx->probes.sent +=1;
        sleep(1);
    }
    signal(SIGINT, SIG_DFL);

    (void)last_errno;
    return EC_SUCCESS;
}
