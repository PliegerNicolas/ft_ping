/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2026/02/12 22:03:48 by nplieger         ###   ########.fr       */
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
    exit_codes_t    exit_code = EC_ERROR;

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

    for (struct addrinfo *ai = ai_list; ai && exit_code != EC_SUCCESS; ai = ai->ai_next) {
        const sock_t    sock = build_icmp_socket(ai->ai_family);

        // Is socket creation fails, we continue. Only the last failure will be reported to the user.
        if (sock.fd < 0)
            continue;
            
        if (!set_icmp_socket_options(options, &sock)) {
            freeaddrinfo(ai_list);
            close(sock.fd);
            ping_error(EC_ERROR, errno, "setsockopt failed");
        }

        //TODO keep info in between ping attempts (probes sent specifically)
        pingctx_t pctx = build_ping_context(options, &sock, ai->ai_addr, ai->ai_addrlen);
        // printf("ai_family: %d, ai_socktype: %d, ai_protocol: %d\n", pctx.socket->ai_family, pctx.socket->ai_socktype, pctx.socket->ai_protocol);
        exit_code = ping_run(&pctx);
        close(sock.fd);

        if (exit_code == EC_SUCCESS)
            break;

        // char ip_str[INET6_ADDRSTRLEN];
        // getnameinfo(ai->ai_addr, ai->ai_addrlen, ip_str, sizeof(ip_str), NULL, 0, NI_NUMERICHOST);
        // printf("ai_family: %d, ai_socktype: %d, ai_protocol: %d, IP: %s\n", ai->ai_family, ai->ai_socktype, ai->ai_protocol, ip_str);
    }

    freeaddrinfo(ai_list);
    return exit_code;
}
