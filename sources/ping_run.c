/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 18:10:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 02:07:45 by nplieger         ###   ########.fr       */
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

static inline bool  enough_packets_sent(const pingctx_t *pctx) {
    assert(pctx);
    return pctx->config.max_packets && (pctx->probes.sent >= pctx->config.max_packets);
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_run(pingctx_t *pctx, int *last_errno) {
    assert(pctx);
    assert(last_errno);

    uint8_t buffer[ICMP_MAX_PAYLOAD_SIZE] = {0}; // Malloc this, keep on stack, init only once outside of ping_run() ?
    size_t  bufflen = 56;

    set_icmp_echo_packet(pctx, buffer, bufflen);

    ping_stop = false;
    signal(SIGINT, sigint_handler);
    while(!ping_stop) {
        if (enough_packets_sent(pctx))
            break;

        printf("Simulating probe sent...\n");
        pctx->probes.sent +=1;
        sleep(1);
    }
    signal(SIGINT, SIG_DFL);

    (void)last_errno;
    return EC_SUCCESS;
}
