/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/17 02:58:36 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

// static void ping_run() {
    
// }

/* * ============================== EXTERNAL ============================== * */

int ping(const config_t *config) {
    assert(config);

    if (!config->host_operand)
        ping_error_and_usage(EX_USAGE, 0, "missing host operand"); // could use err code EDESTADDRREQ

    struct addrinfo hints = build_icmp_addrinfo_hints(config);
    struct addrinfo *ai_matches = NULL;
    
    // printf("family: %d, socktype: %d, protocol: %d, flags: %d\n", hints.ai_family, hints.ai_socktype, hints.ai_protocol, hints.ai_flags);
    // TODO: handle link-local ipv6 addresses ?

    {
        int ai_res = getaddrinfo(config->host_operand, NULL, &hints, &ai_matches);
        if (ai_res) {
            if (DEBUG)
                ping_error(2, 0, "%s: %s", config->host_operand, gai_strerror(ai_res));
            else
                ping_error(2, 0, "unknown host");
        }
    }

    // `build_icmp_addrinfo_hints()` performs most filtering but some remains.
    for(struct addrinfo *ai = ai_matches; ai; ai = ai->ai_next) {
        if (!is_addrinfo_icmp_capable(ai->ai_family, ai->ai_socktype, ai->ai_protocol))
            continue;
        const sock_t    sock = build_icmp_socket(build_optimistic_icmp_socket_config(ai->ai_family, ai->ai_socktype), false); // set better boolean
        if (sock.fd == -1)
            continue;

        printf("=============\n");
        printf("ai_family: %d, ai_socktype: %d, ai_protocol: %d, ai_flags: %d\n", ai->ai_family, ai->ai_socktype, ai->ai_protocol, ai->ai_flags);
        printf("sock.fd: %d, sock.family: %d, sock.type: %d, sock.protocol: %d\n", sock.fd, sock.family, sock.type, sock.protocol);
    }

    // TODO: run ping for each valid address
    // TODO: set socket options after successful socket initialization.
    // TODO add build_icmp_socket(_, true) on last entry ... ? But problem with freeaddrinfo().
    // TODO: if no valid/invalid addresses found, handle errors.
    // TODO: if no valid address found but at least one invalid, handle error.

    freeaddrinfo(ai_matches);
    return EXIT_SUCCESS;
}
