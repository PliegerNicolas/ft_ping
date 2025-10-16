/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   target.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/13 20:30:44 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 00:23:03 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

// static bool is_addrinfo_icmp_capable(const struct addrinfo *ai) {   
//     assert(ai);
    
//     bool    family_ok =
//         (ai->ai_family == AF_INET) ||
//         (ai->ai_family == AF_INET6);

//     bool sock_ok =
//         (ai->ai_socktype == SOCK_RAW) ||
//         (ai->ai_socktype == SOCK_DGRAM);

//     bool proto_ok =
//         (ai->ai_family == AF_INET && (ai->ai_protocol == 0 || ai->ai_protocol == IPPROTO_ICMP)) ||
//         (ai->ai_family == AF_INET6 && (ai->ai_protocol == 0 || ai->ai_protocol == IPPROTO_ICMPV6));

//     return family_ok && sock_ok && proto_ok;
// }

// static int  get_protocol(const char *protocol_name, const int fallback) {
//     struct protoent *protocol_entry = getprotobyname(protocol_name);
//     return protocol_entry ? protocol_entry->p_proto : fallback;
// }

// static int  infer_sock_protocol(const int ai_family) {
//     switch (ai_family) {
//         case AF_INET:
//             return get_protocol("icmp", IPPROTO_ICMP);
//         case AF_INET6:
//             return get_protocol("icmpv6", IPPROTO_ICMPV6);
//         default:
//             return get_protocol("icmp", IPPROTO_ICMP);
//     }
// }

// static icmp_protocol_t  infer_icmp_protocol(int ai_family) {
//     switch(ai_family) {
//         case AF_INET:
//             return ICMP_PROTO_V4;
//         case AF_INET6:
//             return ICMP_PROTO_V6;
//         default:
//             return ICMP_PROTO_UNKNOWN;
//     }
// }

/* * ============================== EXTERNAL ============================== * */

// /**
//  * @brief Resolves a host into a `target_t` with an ICMP-capable socket and address info.
//  * @param host_operand Hostname or IP address to resolve.
//  * @param runtime_flags Flags controlling address resolution behavior (refers to `config_t.runtime_flags`).
//  * @note Doesn't ensure the provided `sockfd` will successfully send ICMP packets.
//  * @return `target_t` with socket info and target address.
//  *         On failure, `.socket.fd == -1`, address is zeroed, and errno is set through `socket()`.
// */
// target_t    resolve_icmp_target(const char *host_operand, const uint32_t runtime_flags) {
//     assert(host_operand);

//     target_t        target = { .socket.fd = -1 };
//     struct addrinfo *addrinfos = NULL;
//     struct addrinfo hints = {
//         .ai_family = configure_ai_family(runtime_flags),
//         .ai_socktype = 0,
//         .ai_protocol = 0,
//         .ai_flags = configure_ai_flags(runtime_flags),
//     };

//     if (getaddrinfo(host_operand, NULL, &hints, &addrinfos) != 0)
//         return target;

//     for (struct addrinfo *ai = addrinfos; ai != NULL; ai = ai->ai_next) {
//         if (!is_addrinfo_icmp_capable(ai))
//             continue;

//         target.socket.family = ai->ai_family;
//         target.socket.socktype = ai->ai_socktype;
//         target.socket.protocol = infer_sock_protocol(ai->ai_family);
//         target.icmp_protocol = infer_icmp_protocol(ai->ai_family);
        
//         int sockfd = socket(target.socket.family, target.socket.socktype, target.socket.protocol);
//         if (sockfd < 0) {
//             target.err_code = errno;
//             continue;
//         }
        
//         target.socket.fd = sockfd;
//         target.addrinfo.addrlen = ai->ai_addrlen;
//         memcpy(&target.addrinfo.addr, ai->ai_addr, ai->ai_addrlen);

//         // TODO: setsockopt

//         break;
//     }

//     freeaddrinfo(addrinfos);
//     return target;
// }
