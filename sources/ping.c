/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:48:58 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/20 16:01:37 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

// static void exit_on_unknown_host(const config_t *restrict config, const int getaddrinfo_code) {
//     assert(config && config->host_operand);
//     if (getaddrinfo_code) {
//         if (DEBUG)
//             ping_error(EC_ERROR, 0, "%s: %s", config->host_operand, gai_strerror(getaddrinfo_code));
//         else
//             ping_error(EC_ERROR, 0, "unknown host");   
//     }
// }

// static void exit_on_last_errno(int errnum) {
//     switch(errnum) {
//         case EPERM:
//         case EACCES:
//             ping_error(EC_ERROR, 0, "lacking privilege for ICMP sock");
//             break;
//         default:
//             ping_error(EC_ERROR, errnum, "%s", strerror(errnum));
//             break;
//     }   
// }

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

static void exit_on_last_errno(int errcode) {
    if (errcode == 0)
        return;

    switch(errcode) {
        case EPERM:
        case EACCES:
            ping_error(EC_ERROR, 0, "lacking privilege for ICMP sock");
            break;
        default:
            ping_error(EC_ERROR, errno, "%s", strerror(errno));
            break;
    }
}

/* * ============================== EXTERNAL ============================== * */

    // TODO: handle link-local ipv6 addresses ?

exit_codes_t    ping(const config_t *config) {
    assert(config);

    struct addrinfo hints = build_icmp_addrinfo_hints(config);
    struct addrinfo *ai_list = NULL;
    sock_t          sock = { .fd = -1 };
    int             errcode = 0;

    if (!config->host_operand)
        ping_error_and_usage(EC_USAGE, 0, "missing host operand"); // could use err code EDESTADDRREQ

    {
        int gai_res = getaddrinfo(config->host_operand, NULL, &hints, &ai_list);
        if (gai_res || !is_gai_icmp_capable(ai_list)) {
            freeaddrinfo(ai_list); // If not initialized by `getaddrinfo()`, kept at NULL. Safe.
            if (DEBUG)
                ping_error(EC_ERROR, 0, "%s: %s", config->host_operand, gai_strerror(gai_res ? gai_res : EAI_NONAME));
            else
                ping_error(EC_ERROR, 0, "unknown host");
        }
    }

    for(struct addrinfo *ai = ai_list; ai; ai = ai->ai_next) {
        // Our gai hints aren't strict enough so we filter out unwanted addresses.
        if (!is_addrinfo_icmp_capable(ai->ai_family, ai->ai_socktype, ai->ai_protocol))
            continue;

        sock = build_icmp_socket(config, ai->ai_family, ai->ai_socktype);
        if (sock.fd < 0)
            continue;

        // TODO: pass errcode
        ping_run(config, sock);
        // if (ping_ctx.error) { // or something
        //     continue;
        // }
    }
    
    freeaddrinfo(ai_list);
    exit_on_last_errno(errcode);
    return EC_ERROR;
}

// exit_codes_t    ping(const config_t *config) {
//     assert(config);

//     sock_t          sock = { .fd = -1 };
//     int             rvalue = EC_ERROR;
//     struct addrinfo hints = build_icmp_addrinfo_hints(config);
//     struct addrinfo *ai_list = NULL;

//     if (!config->host_operand)
//         ping_error_and_usage(EC_USAGE, 0, "missing host operand"); // could use err code EDESTADDRREQ

//     {
//         int ai_res = getaddrinfo(config->host_operand, NULL, &hints, &ai_list);
//         if (ai_res || !is_icmp_capable(ai_list)) {
//             freeaddrinfo(ai_list); // safe even if ai_list is kept at NULL
//             if (DEBUG)
//                 ping_error(EC_ERROR, 0, "%s: %s", config->host_operand, gai_strerror(ai_res ? ai_res : EAI_NONAME));
//             else
//                 ping_error(EC_ERROR, 0, "unknown host"); 
//         }
//     }

//     // Setup epoll fd ?

//     // Assumes ICMP incapable addresses have been filtered
//     for(struct addrinfo *ai = ai_list; ai; ai = ai->ai_next) {
//         if (!is_addrinfo_icmp_capable(ai->ai_family, ai->ai_socktype, ai->ai_protocol))
//             continue;
//         sock = build_icmp_socket(config, ai->ai_family, ai->ai_socktype);
//         if (sock.fd < 0)
//             continue;
//         rvalue = ping_run(config, sock);
//     }

//     freeaddrinfo(ai_list);
//     if (sock.fd < 0) {
//         switch(errno) {
//             case EPERM:
//             case EACCES:
//                 ping_error(rvalue, 0, "lacking privilege for ICMP sock");
//                 break;
//             default:
//                 ping_error(rvalue, errno, "%s", strerror(errno));
//                 break;
//         }   
//     } else if (rvalue != EC_SUCCESS) {
//         ping_error(rvalue, errno, "%s", strerror(errno));
//     }

//     return rvalue;
// }
