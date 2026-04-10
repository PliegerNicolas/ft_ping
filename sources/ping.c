/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/10 22:59:44 by nplieger         ###   ########.fr       */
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
        exit_code = ping_run(&pctx);
        close(sock.fd);

        if (exit_code == EC_SUCCESS)
            break;
    }

    freeaddrinfo(ai_list);
    return exit_code;
}


// first ping x2 average rtt that's weard => due to kernel overhead on retrieval. My current solution ius ok but would be more precise to use embedded timestamp from the pkg.
// some ctrl+c fks it up.