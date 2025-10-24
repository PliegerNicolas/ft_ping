/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 01:56:32 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_ICMP_H
# define PING_ICMP_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <assert.h> // FOR: assert()
# include <errno.h> // FOR: errno
# include <stdbool.h> // FOR: bool
# include <unistd.h> // FOR: close()

# include <sys/types.h> // FOR: size_t, ssize_t, pid_t...
# include <sys/socket.h> // FOR: socket(), sendto(), recvfrom(), sockaddr ...
# include <netdb.h> // FOR: getaddrinfo(), addrinfo ...

# include <netinet/ip_icmp.h> // FOR: icmphdr
# include <netinet/icmp6.h> // FOR: icmp6_hdr
# include <netinet/ip6.h> // FOR: ip6_hdr

# include <sys/time.h> // FOR: timeval...
# include <time.h> // FOR: timespec, clock_gettime()...

/* Non libc */

/* Annexe headers */
# include "ping_error.h"
# include "ping_config.h"
# include "ping.h"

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
# define IPV6_DATAGRAM_SIZE ((uint32_t)((uint32_t)UINT16_MAX + (uint32_t)sizeof(struct ip6_hdr)))
/** @note Factual max payload size. May causes fragmentation when > Maximum transmission unit (MTU). */
# define ICMPV6_MAX_PAYLOAD_SIZE (UINT16_MAX - sizeof(struct icmp6_hdr))

/* Protocols: common */

/** @note Max ICMP payload size for all available ICMP protocols */
# define ICMP_MAX_PAYLOAD_SIZE (MAX(ICMPV4_MAX_PAYLOAD_SIZE, ICMPV6_MAX_PAYLOAD_SIZE))
/** @note Max ICMP payload size for all available ICMP protocols */
# define ICMP_MIN_PAYLOAD_SIZE (ICMP_TIMESTAMP_SIZE)

/** @note Stored at the start of ICMP payload to allow statement RTT calculation via the echo reply. */
# define ICMP_TIMESTAMP_SIZE (sizeof(struct timespec))

# define ICMP_DEFAULT_PAYLOAD_SIZE (64)

// # define MAX_PATTERN_SIZE (16)
// # define MAX_WAIT_SEC (10)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct config_s config_t; // cf. config.h
typedef struct ping_context_s pingctx_t; // cf. ping.h

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

typedef union icmphdr_union {
    struct icmphdr      v4;
    struct icmp6_hdr    v6;
} icmphdr_union_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

// addrinfo.c

struct addrinfo build_icmp_addrinfo_hints(const config_t *config);
bool            is_addrinfo_icmp_capable(const int ai_family, const int ai_socktype, const int ai_protocol);

// socket.c

sock_t          build_icmp_socket(const config_t *restrict config, const int ai_family, const int ai_socktype, int *last_errno);

// checksum.c

uint16_t        compute_checksum(const uint8_t *buffer, size_t len);

// packet.c

size_t          set_icmp_echo_packet(const pingctx_t *pctx, uint8_t *buffer, const size_t bufflen);


#endif // PING_ICMP_H