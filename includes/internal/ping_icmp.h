/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/29 01:14:03 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_ICMP_H
# define PING_ICMP_H

// _POSIX_C_SOURCE for POSIX (struct timespec, getaddrinfo, etc.)
# ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L
# endif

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
# include <netinet/ip.h> // FOR: ip (a.k.a. ip_hdr)

# include <sys/time.h> // FOR: timeval...
# include <time.h> // FOR: timespec, clock_gettime()...

/* Non libc */

/* Annexe headers */
# include "ping_error.h"
# include "ping_options.h"
# include "ping_iphdr.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

// - ICMP payload: data after the ICMP header.
// - ICMP message: ICMP header + ICMP payload.
// - ICMP packet: IP header + ICMP message + ICMP payload.

/* Protocols: ICMP (RFC792) */

# define ICMP4_HEADER_SIZE (sizeof(struct icmphdr))
# define ICMP4_MAX_MESSAGE_SIZE (IP4_MAX_PAYLOAD_SIZE)
# define ICMP4_MIN_MESSAGE_SIZE (ICMP4_HEADER_SIZE)
# define ICMP4_MAX_PAYLOAD_SIZE (ICMP4_MAX_MESSAGE_SIZE - ICMP4_HEADER_SIZE)
# define ICMP4_MIN_PAYLOAD_SIZE (0)
# define ICMP4_MAX_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_MAX_MESSAGE_SIZE)

/* Protocols: and ICMPv6 (RFC4443) */

# define ICMP6_HEADER_SIZE (sizeof(struct icmp6_hdr))
# define ICMP6_MAX_PAYLOAD_SIZE (ICMP6_MAX_MESSAGE_SIZE - ICMP6_HEADER_SIZE)
# define ICMP6_MIN_PAYLOAD_SIZE (0)
# define ICMP6_MAX_MESSAGE_SIZE (IP6_MAX_PAYLOAD_SIZE)
# define ICMP6_MIN_MESSAGE_SIZE (ICMP6_HEADER_SIZE + 0)
# define ICMP6_MAX_PACKET_SIZE (IP6_HEADER_SIZE + ICMP6_MAX_MESSAGE_SIZE)

/* Protocols: common */

# define ICMP_MIN_HEADER_SIZE (MIN(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))
# define ICMP_MAX_HEADER_SIZE (MAX(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))
# define ICMP_MAX_MESSAGE_SIZE (MAX(ICMP4_MAX_MESSAGE_SIZE, ICMP6_MAX_MESSAGE_SIZE))
# define ICMP_MIN_MESSAGE_SIZE (MIN(ICMP4_MIN_MESSAGE_SIZE, ICMP6_MIN_MESSAGE_SIZE))
# define ICMP_MAX_PAYLOAD_SIZE (MAX(ICMP4_MAX_PAYLOAD_SIZE, ICMP6_MAX_PAYLOAD_SIZE))
# define ICMP_MIN_PAYLOAD_SIZE (MIN(ICMP4_MIN_PAYLOAD_SIZE, ICMP6_MIN_PAYLOAD_SIZE))
# define ICMP_MAX_PACKET_SIZE (MAX(ICMP4_MAX_PACKET_SIZE, ICMP6_MAX_PACKET_SIZE))

# define ICMP_MSG_CONTROL_SIZE (512)

/* Default option values */

# define ICMP_DEFAULT_COUNT (0) // 0 means infinite.
# define ICMP_DEFAULT_TIMEOUT_S (-1) // -1 means infinite.
# define ICMP_DEFAULT_LINGER_S (10)
# define ICMP_DEFAULT_PRELOAD (0) // 0 means no preload.
# define ICMP_DEFAULT_INTERVAL_S (1.0f)
# define ICMP_DEFAULT_PAYLOAD_SIZE (64 - ICMP_MAX_HEADER_SIZE)
# define ICMP_DEFAULT_HEX_PATTERN (NULL)
# define ICMP_DEFAULT_TTL (0) // 0 means the kernel default TTL.
# define ICMP_DEFAULT_TOS (0) // 0 means the kernel default TOS/DSCP.
# define ICMP_DEFAULT_IP_TIMESTAMP_FLAG (IP_TIMESTAMP_TSADDR)

# define ICMP_MIN_INTERVAL_S (0.010f)

# define ICMP_MAX_LINGER_S (10)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

/* ICMP request */

typedef union icmphdr_u {
    struct icmphdr      v4;
    struct icmp6_hdr    v6;
} icmphdr_t;

typedef struct icmpmsg_s {
    /** @brief The data used to populate the ICMP message (hdr + payload). */
    struct {
        icmphdr_t       header;
        size_t          header_len;
    } data;
    uint8_t message[ICMP_MAX_PAYLOAD_SIZE];
    size_t  message_len;
} icmpmsg_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./addrinfo_hint.c */

struct addrinfo build_icmp_addrinfo_hints(const options_t *restrict config);

/* ./socket.c */

sock_t          build_icmp_socket(const int ai_family);

/* ./socket_options.c */

bool            set_icmp_socket_options(const options_t *config, const sock_t *sock);

/* ./echo_request_builder.c */

void            init_icmp_echo_request_builder(icmpmsg_t *builder, const pingctx_t *pctx);
void            upsert_icmp_echo_request_builder(icmpmsg_t *builder, const pingctx_t *pctx);

/* ./icmp_response_parser.c */

exit_codes_t    parse_icmp_echo_response(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr, const uint8_t *icmp_msg, const size_t icmp_msg_len);

/* ./checksum.c */

uint16_t        compute_checksum(const uint8_t *buffer, size_t len);

/* ./size.c */

size_t          get_icmphdr_size(const int ai_family);

#endif // PING_ICMP_H