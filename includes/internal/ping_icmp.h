/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2026/03/30 19:29:08 by nplieger         ###   ########.fr       */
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
# include <netinet/ip.h> // FOR: ip (a.k.a. ip_hdr)

# include <sys/time.h> // FOR: timeval...
# include <time.h> // FOR: timespec, clock_gettime()...

/* Non libc */

/* Annexe headers */
# include "ping_error.h"
# include "ping_options.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

// - ICMP payload: data after the ICMP header.
// - ICMP message: ICMP header + ICMP payload.
// - ICMP packet: IP header + ICMP message + ICMP payload.

/* Protocols: IPv4 (RFC791), ICMP (RFC792) */

# define IP4_HEADER_SIZE (sizeof(struct iphdr))
# define IP4_MAX_PAYLOAD_SIZE (UINT16_MAX - IP4_HEADER_SIZE)

# define ICMP4_HEADER_SIZE (sizeof(struct icmphdr))
# define ICMP4_MAX_MESSAGE_SIZE (IP4_MAX_PAYLOAD_SIZE)
# define ICMP4_MIN_MESSAGE_SIZE (ICMP4_HEADER_SIZE)
# define ICMP4_MAX_PAYLOAD_SIZE (ICMP4_MAX_MESSAGE_SIZE - ICMP4_HEADER_SIZE)
# define ICMP4_MIN_PAYLOAD_SIZE (0)
# define ICMP4_MAX_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_MAX_MESSAGE_SIZE)

/* Protocols: IPv6 (RFC8200), and ICMPv6 (RFC4443) */

# define IP6_HEADER_SIZE (sizeof(struct ip6_hdr))
# define IP6_MAX_PAYLOAD_SIZE (UINT16_MAX)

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
# define ICMP_DEFAULT_PAYLOAD_SIZE (64 - ICMP_MAX_HEADER_SIZE)
# define ICMP_DEFAULT_HEX_PATTERN ("0123456789abcdef")
# define ICMP_DEFAULT_TTL (0) // 0 means the kernel default TTL.
# define ICMP_DEFAULT_TOS (0) // 0 means the kernel default TOS/DSCP.
# define ICMP_DEFAULT_IP_TIMESTAMP_FLAG (IP_TIMESTAMP_TSADDR)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct options_s options_t; // cf. ping_options.h
typedef struct ping_context_s pingctx_t; // cf. ping.h

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

/* Ping context */

typedef struct ping_context_config_s {
    uint16_t        ident;
    unsigned        max_probes;
    unsigned        timeout_s;      /**< Ignored if ?. Matches `options_t.timeout_secs. Stop pinging after `timeout` seconds. */
    unsigned        linger_s;       /**< Ignored if ?. Matches `options_t.linger`. If ping should exit naturally, wait `linger` seconds more for responses. */
    unsigned        preload;        /**< Ignored if 0. Matches `options_t.preload`. Spams `preload` probes before adopting normal behaviour. */
    int             payload_size;
    const char      *hex_pattern;
} ping_ctx_config_t;

typedef struct ping_context_probes_s {
    unsigned    sent;
    // TODO: duplicats ?
    unsigned    received;
    unsigned    failed;
    unsigned    timed_out;
} ping_ctx_probes_t;

typedef struct ping_context_stats_s {
    struct timespec start_time;
    struct timespec last_sent_probe_time;
    struct timespec last_received_probe_time;
    double          rtt_min;
    double          rtt_max;
    double          rtt_avg;
    double          rtt_smean;
} ping_ctx_stats_t;

typedef struct ping_context_s {
    const sock_t    *socket;
    struct {
        const struct sockaddr_storage addr;
        const socklen_t addrlen;
        const char *host_operand;
        char ip[INET6_ADDRSTRLEN];
    } dest;
    const ping_ctx_config_t config;
    ping_ctx_probes_t probes;
    ping_ctx_stats_t stats;
    union {
        uint8_t modes; // Access all bitmask flags at once.
        struct { // Or access them per value.
            uint8_t    mode_verbose:1;
            uint8_t    mode_flood:1;
            uint8_t    mode_numeric:1;
        };
    };
} pingctx_t;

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

exit_codes_t    parse_icmp_echo_response(const pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr);

/* ./checksum.c */

uint16_t        compute_checksum(const uint8_t *buffer, size_t len);

#endif // PING_ICMP_H