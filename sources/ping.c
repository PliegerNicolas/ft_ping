/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/21 04:14:09 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/**
 * @note One extra loop, but improves code structure and readability.
 * @return `true` if there is at least one ICMP-capable addrinfo.
*/
static bool is_gai_icmp_capable(const struct addrinfo *ai_list) {
    for (const struct addrinfo *ai = ai_list; ai; ai = ai->ai_next)
        if (is_addrinfo_icmp_capable(ai->ai_family, ai->ai_socktype, ai->ai_protocol))
            return true;
    return false;
}

/* * ============================== EXTERNAL ============================== * */

exit_codes_t    ping(const config_t *config) {
    assert(config);

    if (!config->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand");

    struct addrinfo hints = build_icmp_addrinfo_hints(config);
    struct addrinfo *ai_list = NULL;
    int             last_errno = 0;
    int             exit_code = EC_ERROR;

    {
        int gai_res = getaddrinfo(config->host_operand, NULL, &hints, &ai_list);
        if (gai_res || !is_gai_icmp_capable(ai_list)) {
            freeaddrinfo(ai_list); // If not initialized by `getaddrinfo()` is kept at NULL, thus Safe.
            if (DEBUG)
                ping_error(EC_ERROR, 0, "%s: %s", config->host_operand, gai_strerror(gai_res ? gai_res : EAI_NONAME));
            else
                ping_error(EC_ERROR, 0, "unknown host");
        }
    }

    for(struct addrinfo *ai = ai_list; ai; ai = ai->ai_next) {
        // `getaddrinfo()`s filter might be too permissive: let's add an extra filter.
        if (!is_addrinfo_icmp_capable(ai->ai_family, ai->ai_socktype, ai->ai_protocol))
            continue;

        sock_t      sock = build_icmp_socket(config, ai->ai_family, ai->ai_socktype, &last_errno);
        if (sock.fd < 0)
            continue;

        {
            pingctx_t   pctx = init_ping_context(config, &sock, ai);
            exit_code = ping_run(&pctx, &last_errno);
        }

        close(sock.fd);
        if (exit_code == EC_SUCCESS)
            break;
    }

    freeaddrinfo(ai_list);
    if (last_errno) {
        switch (last_errno) {
            case EPERM:
            case EACCES:
                ping_error(EC_ERROR, 0, "lacking privilege for ICMP sock");
                break;
            // TODO: add more
            default:
                ping_error(EC_ERROR, last_errno, "%s", strerror(last_errno));
                break;
        }
    }
    return exit_code;
}
