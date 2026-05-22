/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/19 18:28:16 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/22 10:28:53 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping(const options_t *options) {
    assert(options);

    struct addrinfo hints = {0};
    struct addrinfo *ai_list = NULL;
    int             gai_res = 0;
    sock_t          socket = {0};
    netaddr_t       dest = {0};

    if (!options->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand");

    hints = build_icmp_addrinfo_hints(options);
    gai_res = getaddrinfo(options->host_operand, NULL, &hints, &ai_list);

    if (gai_res != 0) {
        freeaddrinfo(ai_list);
        if (DEBUG)
            ping_error(EC_ERROR, 0, "%s: %s", options->host_operand, gai_strerror(gai_res));
        else
            ping_error(EC_ERROR, 0, "unknown host");
    }

    bool    found_routable_addr = false;
    for (struct addrinfo *curr_ai = ai_list; curr_ai; curr_ai = curr_ai->ai_next) {
        socket = build_icmp_socket(curr_ai->ai_family);

        if (socket.fd < 0)
            continue;

        if (!set_icmp_socket_options(options, &socket)) {
            freeaddrinfo(ai_list);
            close(socket.fd);
            ping_error(EC_ERROR, errno, "setsockopt failed");
        }

        memcpy(&dest.sockaddr, curr_ai->ai_addr, curr_ai->ai_addrlen);
        dest.sockaddr_len = curr_ai->ai_addrlen;

        if (is_address_routable(&dest)) {
            found_routable_addr = true;
            break;
        }

        close(socket.fd);
    }
    
    freeaddrinfo(ai_list);
    if (!found_routable_addr) // TODO: Trigger aussi quand pas assez de perms. À corriger.
        ping_error(EC_ERROR, 0, "unknown host");

    pingctx_t   pctx = new_ping_context(options);
    pingio_t    pio = new_ping_io();
    pio.ops.init(&pio, &socket, &dest, options->host_operand);

    const exit_codes_t  ecode = ping_loop(&pctx, &pio);

    close(socket.fd);
    return ecode;
}


// TODO: implement anciliary data parsing in resp_t.
// TODO: better `ping` for ease of read.
// TODO: finish resp->ops.well_formed
// TODO: sudo ./ft_ping localhost --size 24 marked as corrupted.