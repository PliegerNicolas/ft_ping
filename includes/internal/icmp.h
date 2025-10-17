/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   icmp.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/17 02:37:08 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef ICMP_H
# define ICMP_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <assert.h> // FOR: assert()
# include <errno.h> // FOR: errno
# include <stdbool.h> // FOR: bool

# include <sys/types.h> // FOR: size_t, ssize_t, pid_t...
# include <sys/socket.h> // FOR: socket(), sendto(), recvfrom(), sockaddr, ...
# include <netdb.h> // FOR: getaddrinfo(), addrinfo, ...

/* Non libc */

/* Annexe headers */
# include "error.h"
# include "config.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* Protocols: IPv4 (RFC791), ICMP (RFC792) */

/** @note RFC791: total size is 16 bits. */
# define IPV4_DATAGRAM_SIZE (UINT16_MAX)
/** @note Factual max payload size. May causes fragmentation when > Maximum transmission unit (MTU). */
# define ICMPV4_MAX_PAYLOAD_SIZE (IPV4_DATAGRAM_SIZE - sizeof(struct ip) - sizeof(struct icmphdr))

/* Protocols: IPv6 (RFC8200), and ICMPv6 (RFC4443) */

/** @note RFC8200: total payload size is 16 bits. Header is 40 bytes. */
# define IPV6_DATAGRAM_SIZE (UINT16_MAX + sizeof(struct ip6_hdr))
/** @note Factual max payload size. May causes fragmentation when > Maximum transmission unit (MTU). */
# define ICMPV6_MAX_PAYLOAD_SIZE (IPV6_DATAGRAM_SIZE - sizeof(struct ip6_hdr) - sizeof(struct icmp6_hdr))



/* Arbitrary */

// /** @note Stored at the start of ICMP payload to allow statement RTT calculation via the echo reply. */
// #define ICMP_TIMESTAMP_SIZE (sizeof(struct timeval))

// /** @note Arbitrary size (applies for IPv4 and IPv6). */
// # define ICMP_MIN_PAYLOAD_SIZE (ICMP_TIMESTAMP_SIZE)
// /** @note Standardised for historical reasons (applies for IPv4 and IPv6). */
// # define ICMP_DEFAULT_PAYLOAD_SIZE (64 - sizeof(struct icmphdr))

// /* Protocols: IPv4 (RFC791), ICMP (RFC792) */

// /** @note RFC791: total size is 16 bits. */
// # define IPV4_DATAGRAM_SIZE (UINT16_MAX)
// /** @note Factual max payload size. May causes fragmentation when > Maximum transmission unit (MTU). */
// # define ICMP_MAX_PAYLOAD_SIZE (IPV4_DATAGRAM_SIZE - sizeof(struct ip) - sizeof(struct icmphdr))

// /* Protocols: IPv6 (RFC8200), and ICMPv6 (RFC4443) */

// /** @note RFC8200: total payload size is 16 bits. Header is 40 bytes. */
// # define IPV6_DATAGRAM_SIZE (UINT16_MAX + sizeof(struct ip6_hdr))
// /** @note Factual max payload size. May causes fragmentation when > Maximum transmission unit (MTU). */
// # define ICMPV6_MAX_PAYLOAD_SIZE (IPV6_DATAGRAM_SIZE - sizeof(struct ip6_hdr) - sizeof(struct icmp6_hdr))
// /** @note Factual minimum payload size. As we always desire at least the timestamp. */
// # define ICMPV6_MIN_PAYLOAD_SIZE (TIMESTAMP_SIZE)

// # define MAX_PATTERN_SIZE (16)
// # define MAX_WAIT_SEC (10)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct config_s config_t; // cf. config.h

/* * ================================ ENUMS ================================ * */

// typedef enum icmp_protocol_e {
//     ICMP_PROTO_UNKNOWN  = 0,
//     ICMP_PROTO_V4       = 1,
//     ICMP_PROTO_V6       = 2,
// } icmp_proto_t;

/* * =============================== STRUCTS =============================== * */

typedef struct socket_config_s {
    int family;
    int type;
    int protocol;
} sockcfg_t;

typedef struct socket_s {
    int fd;
    int family;
    int type;
    int protocol;
} sock_t;

// /**
//  * @brief Holds information about the network target of our ping command
//  * and how it's accessed.
// */
// typedef struct target_s {
//     icmp_proto_t icmp_protocol;
//     struct {
//         int fd;
//         int family;
//         int socktype;
//         int protocol;
//     } socket;
//     struct {
//         struct sockaddr_storage addr;
//         socklen_t               addrlen;
//     } addrinfo;
//     int err_code;
// } target_t;

// typedef struct icmp_packet_s {
//     icmp_proto_t protocol;
//     union {
//         struct icmphdr      icmp4;
//         struct icmp6_hdr    icmp6;
//     } header;
//     size_t  payload_len;
//     char    payload[ICMPV6_MAX_PAYLOAD_SIZE];
// } icmp_pkt_t;

// typedef struct icmp_context_s {
//     icmp_pkt_t  pkt;
// } icmp_ctx_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

// addrinfo.c

struct addrinfo build_icmp_addrinfo_hints(const config_t *config);
bool            is_addrinfo_icmp_capable(const int ai_family, const int ai_socktype, const int ai_protocol);

// socket.c

sockcfg_t       build_optimistic_icmp_socket_config(const int ai_family, const int ai_socktype);
sock_t          build_icmp_socket(const sockcfg_t optimistic_scfg, const bool requisite);
// void            init_icmp_socket(sock_t *sock, const bool requisite);
// void            set_icmp_socket_options(const config_t *restrict config, const sock_t *sock);

#endif // ICMP_H