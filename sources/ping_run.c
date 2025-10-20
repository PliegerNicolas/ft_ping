/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_run.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 18:10:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/20 22:30:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

volatile sig_atomic_t   running = true;

void    sigint_handler(int sig) {
    (void)sig;
    running = false;
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping_run(const config_t *config, int *last_errno, const sock_t sock) {
    pingctx_t   pctx = {0};

    running = true;
    signal(SIGINT, sigint_handler);
    while(running) {
        printf("Looping\n");
    }
    signal(SIGINT, SIG_DFL);

    (void)config;
    (void)last_errno;
    (void)sock;
    return EC_SUCCESS;
}