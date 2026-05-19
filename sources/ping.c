/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/18 20:00:29 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static bool is_address_routable(const netaddr_t *dest) {
    assert(dest && dest->sockaddr_len > 0);

    int probe_fd = socket(dest->sockaddr.ss_family, SOCK_DGRAM, 0);
    if (probe_fd < 0)
        return false;

    if (connect(probe_fd, (const struct sockaddr *)&dest->sockaddr, dest->sockaddr_len) < 0)
        if (errno == ENETUNREACH || errno == EHOSTUNREACH)
            return close(probe_fd), false;
    return close(probe_fd), true;
}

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

    pingctx_t   pctx = build_ping_context(options);
    pingio_t    pio = {0};
    init_ping_io(&pio, &socket, options->host_operand, &dest);

    const exit_codes_t  ecode = ping_loop(&pctx, &pio);

    close(socket.fd);
    return ecode;
}
