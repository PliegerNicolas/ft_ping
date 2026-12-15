/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/19 18:28:16 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/** @return Exits on failure or initializes `ai_list`. */
void    init_address_info_list(const struct config_s *cfg, struct addrinfo **ai_list) {
    assert(cfg);
    assert(ai_list && *ai_list == NULL);

    struct addrinfo hints = build_icmp_addrinfo_hints(cfg);
    const int       gai_status = getaddrinfo(cfg->host_operand, NULL, &hints, ai_list);
    
    if (gai_status != 0) {
        if (*ai_list)
            freeaddrinfo(*ai_list);
        if (DEBUG)
            ping_error(EC_ERROR, 0, "%s: %s", cfg->host_operand, gai_strerror(gai_status));
        else
            ping_error(EC_ERROR, 0, "unknown host");
    }
}

static size_t  get_max_payload_size(const int family) {
    return family == AF_INET6 ? ICMP6_MAX_PAYLOAD_SIZE : ICMP4_MAX_PAYLOAD_SIZE;
}

static exit_codes_t exit_ping(const exit_codes_t ecode, sock_t *socket, pingio_t *pio) {
    if (socket && socket->fd >= 0)
        close(socket->fd);
    if (pio)
        del_ping_io(pio);
    return ecode;
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping(const struct config_s *cfg) {
    assert(cfg);

    if (!cfg->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand");

    struct addrinfo *ai_list = NULL;
    init_address_info_list(cfg, &ai_list);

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

    // The size limit depends on the IP version, only known once the host is resolved.
    if (cfg->size > get_max_payload_size(dest_addr.sockaddr.ss_family)) {
        close(socket.fd);
        ping_error(EXIT_FAILURE, 0, "option value too big: %u", cfg->size);
    }

    if (!set_icmp_socket_options(cfg, &socket)) {
        close(socket.fd);
        ping_error(EC_ERROR, errno, "setsockopt failed");
    }

    // Even for SOCK_DGRAM (connectionless socket), we use `connect()` to set a default destination
    // and restrict received packets to that peer (kernel-side filtering).
    if (connect(socket.fd, (const struct sockaddr*)&dest_addr.sockaddr, dest_addr.sockaddr_len) == -1) {
        close(socket.fd);
        ping_error(EC_ERROR, errno, "connect failed");
    }

    drop_privileges();

    pingctx_t   pctx = new_ping_context(cfg);
    errno = 0;
    pingio_t    pio = new_ping_io(&socket);
    if (errno)
        return ping_error(0, errno, "Failed ping I/O initialization"), exit_ping(EC_ERROR, &socket, &pio);

    pio.ops.init(&pio, &socket, &dest_addr, cfg->host_operand);

    return exit_ping(ping_loop(&pctx, &pio), &socket, &pio);
}
