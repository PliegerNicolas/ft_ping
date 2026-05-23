/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/19 18:28:16 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/23 20:13:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/** @return Exits on failure or initializes `ai_list`. */
void    init_address_info_list(const options_t *options, struct addrinfo **ai_list) {
    assert(options);
    assert(ai_list && *ai_list == NULL);

    struct addrinfo hints = build_icmp_addrinfo_hints(options);
    const int       gai_status = getaddrinfo(options->host_operand, NULL, &hints, ai_list);

    if (gai_status != 0) {
        freeaddrinfo(*ai_list);
        if (DEBUG)
            ping_error(EC_ERROR, 0, "%s: %s", options->host_operand, gai_strerror(gai_status));
        else
            ping_error(EC_ERROR, 0, "unknown host");
    }
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping(const options_t *options) {
    assert(options);

    if (!options->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand");

    struct addrinfo *ai_list = NULL;
    init_address_info_list(options, &ai_list);

    sock_t      socket = {0};
    netaddr_t   dest_addr = {0};

    for (struct addrinfo *ai = ai_list; ai; ai = ai->ai_next) {
        memcpy(&dest_addr.sockaddr, ai->ai_addr, ai->ai_addrlen);
        dest_addr.sockaddr_len = ai->ai_addrlen;

        if (!is_address_routable(&dest_addr)) {
            memset(&dest_addr, 0, sizeof(dest_addr));
            continue;
        }

        socket = build_icmp_socket(ai->ai_family);
        if (socket.fd >= 0)
            break;
    }

    freeaddrinfo(ai_list);
    if (socket.fd < 3)
        ping_error(EC_NO_REPLY, 0, "unknown host");
    
    printf("socket: %d\n", socket.fd);

    if (!set_icmp_socket_options(options, &socket)) {
        close(socket.fd);
        ping_error(EC_ERROR, errno, "setsockopt failed");
    }

    pingctx_t   pctx = new_ping_context(options);
    pingio_t    pio = new_ping_io();

    pio.ops.init(&pio, &socket, &dest_addr, options->host_operand);

    const exit_codes_t  ecode = ping_loop(&pctx, &pio);
    return close(socket.fd), ecode;
}

// TODO: sudo ./ft_ping localhost --size 24 marked as corrupted.