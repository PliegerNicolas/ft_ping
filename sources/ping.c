/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 21:30:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

static void exit_on_unknown_host(const config_t *restrict config, const int getaddrinfo_code) {
    assert(config && config->host_operand);
    if (getaddrinfo_code) {
        if (DEBUG)
            ping_error(EC_ERROR, 0, "%s: %s", config->host_operand, gai_strerror(getaddrinfo_code));
        else
            ping_error(EC_ERROR, 0, "unknown host");   
    }
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping(const config_t *config) {
    assert(config);

    if (!config->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand"); // could use err code EDESTADDRREQ

    sock_t          sock = { .fd = -1 };
    int             rvalue = EC_SUCCESS;
    size_t          total_addresses, icmp_incapable_addresses = 0;
    struct addrinfo hints = build_icmp_addrinfo_hints(config);
    struct addrinfo *ai_matches = NULL;
    
    // TODO: handle link-local ipv6 addresses ?

    {
        int ai_res = getaddrinfo(config->host_operand, NULL, &hints, &ai_matches);
        exit_on_unknown_host(config, ai_res);
    }

    // `build_icmp_addrinfo_hints()` performs most filtering but some remains.
    for(struct addrinfo *ai = ai_matches; ai; ai = ai->ai_next) {
        total_addresses += 1;
        if (!is_addrinfo_icmp_capable(ai->ai_family, ai->ai_socktype, ai->ai_protocol)) {
            icmp_incapable_addresses += 1;
            continue;
        }

        sock = build_icmp_socket(config, ai->ai_family, ai->ai_socktype);
        if (sock.fd < 0)
            continue;
        rvalue = ping_run(sock);
    }

    freeaddrinfo(ai_matches);
    if (total_addresses == icmp_incapable_addresses)
        exit_on_unknown_host(config, EAI_NONAME);
    return rvalue;
}
