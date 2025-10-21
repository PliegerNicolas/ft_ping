/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/21 04:04:08 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

pingctx_t   init_ping_context(const config_t *config, const sock_t *sock, const struct addrinfo *ai) {
    assert(config);
    assert(sock && sock->fd >= 0);
    assert(ai);

    pingctx_t   ctx = {
        .socket = sock,
        .dest = {
            .addr = *((struct sockaddr_storage *)ai->ai_addr),
            .addrlen = ai->ai_addrlen,
        },
        .config = {
            .max_packets = config->count,
            .timout_s = config->timeout_secs,
            .linger_s = config->linger_secs,
            .preload = config->preload,
        },
    };

    ctx.mode_verbose = config->rtf_flood;
    ctx.mode_flood = config->rtf_flood;
    ctx.mode_numeric = config->rtf_numeric;

    return ctx;
}