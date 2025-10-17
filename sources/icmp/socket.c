/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:39:19 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/17 02:56:17 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

// static bool is_icmp_compatible(const sock_t *sock) {
//     assert(sock);

//     // Must be either IPv4 or IPv6
//     bool    family_ok =
//         sock->family == AF_INET ||
//         sock->family == AF_INET6;
//     // Must be either SOCK_DGRAM or SOCK_RAW.
//     bool    type_ok =
//         sock->type == SOCK_DGRAM ||
//         sock->type == SOCK_RAW;
//     // Must be either IPPROTO_ICMP for IPv4 or IPPROTO_ICMPV6 for IPv6.
//     bool proto_ok =
//         (sock->family == AF_INET  && sock->protocol == IPPROTO_ICMP) ||
//         (sock->family == AF_INET6 && sock->protocol == IPPROTO_ICMPV6);

//     return family_ok && type_ok && proto_ok;
// }

// static bool is_icmp_compatible_addrinfo(const struct addrinfo *restrict ai) {
//     assert(ai);

//     bool    family_ok =
//         ai->ai_family == AF_INET ||
//         ai->ai_family == AF_INET6;

//     bool    type_ok =
//         ai->ai_socktype == SOCK_DGRAM ||
//         ai->ai_socktype == SOCK_RAW;

//     bool    protocol_ok =
//         ai->ai_protocol 

// //   int ai_flags;			/* Input flags.  */
// //   int ai_family;		/* Protocol family for socket.  */
// //   int ai_socktype;		/* Socket type.  */
// //   int ai_protocol;		/* Protocol for socket.  */
// };

static sock_t   init_sock(const sockcfg_t scfg) {
    return (sock_t) {
        .fd = -1,
        .family = scfg.family,
        .type = scfg.type,
        .protocol = scfg.protocol,
    };
}

/* * ============================== EXTERNAL ============================== * */

/**
 * @brief Creates a ICMP-compatible socket.
 * @param optimistic_scfg Optimistic socket configuration (cf. `build_optimistic_icmp_socket_config()`).
 * @param requisite If `true`, exits on failure.
 * @note If unprivileged DGRAM ICMP socket aren't allowed, it attempts to create a SOCK_RAW socket as fallback.
 * @return `sock.fd >= 0` indicates success, otherwise failure.
*/
sock_t  build_icmp_socket(const sockcfg_t optimistic_scfg, const bool requisite) {
    sock_t  sock = init_sock(optimistic_scfg);

    sock.fd = socket(sock.family, sock.type, sock.protocol);

    if (sock.fd < 0 && sock.type == SOCK_DGRAM) {
        switch(errno) {
            case EACCES:
            case EPERM:
            case EPROTONOSUPPORT:
            case EAFNOSUPPORT:
                sock.type = SOCK_RAW;
                sock.fd = socket(sock.family, sock.type, sock.protocol);
                break;
            default:
                break;
        }
    }

    if (sock.fd < 0 && requisite) {
        switch (errno) {
            case EPERM:
            case EACCES:
                ping_error(EXIT_FAILURE, 0, "lacking privilege for ICMP sock");
                break;
            default:
                ping_error(EXIT_FAILURE, errno, "%s", strerror(errno));
                break;
        }
    }

    return sock;    
}

// /**
//  * @brief Creates a ICMP-compatible socket.
//  * @param sock Desired socket configuration. `sock_t.fd` should be set to -1.
//  * @param requisite If true, exits on failure.
//  * @note If unprivileged DGRAM ICMP socket aren't allowed, it attempts to create a SOCK_RAW socket as fallback.
//  * @return The `sock_t` is updated in-place; `sock->fd >= 0` indicates success, otherwise the socket creation failed.
// */
// void    init_icmp_socket(sock_t *sock, const bool requisite) {

//     if (sock->fd >= 0)
//         return;

//     if (requisite) {
//         switch (errno) {
//             case EPERM:
//             case EACCES:
//                 ping_error(EXIT_FAILURE, 0, "lacking privilege for ICMP socket");
//                 break;
//             default:
//                 ping_error(EXIT_FAILURE, errno, "%s", strerror(errno));
//                 break;
//         }
//     }
// }

// void    set_icmp_socket_options(const config_t *restrict config, const sock_t *sock) {
//     assert(config);
//     assert(sock && sock->fd >= 0);
// }
