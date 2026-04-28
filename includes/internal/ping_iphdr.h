/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_iphdr.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/07 22:57:05 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/28 18:17:43 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_IPHDR_H
# define PING_IPHDR_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <assert.h> // FOR: assert()
# include <errno.h> // FOR: errno
# include <sys/types.h> // FOR: size_t...
# include <sys/socket.h> // for msghdr, cmsg...
# include <netinet/ip.h> // FOR: struct iphdr
# include <netinet/ip6.h> // FOR: struct ip6_hdr

/* Non libc */

/* Annexe headers */
# include "ping_options.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

// - ICMP payload: data after the ICMP header.
// - ICMP message: ICMP header + ICMP payload.
// - ICMP packet: IP header + ICMP message + ICMP payload.

/* Protocols: IPv4 (RFC791) */

# define IP4_HEADER_SIZE (sizeof(struct iphdr))
# define IP4_MAX_PAYLOAD_SIZE (UINT16_MAX - IP4_HEADER_SIZE)

/* Protocols: IPv6 (RFC8200) */

# define IP6_HEADER_SIZE (sizeof(struct ip6_hdr))
# define IP6_MAX_PAYLOAD_SIZE (UINT16_MAX)

/* Protocols: common */

# define IP_MIN_HEADER_SIZE (MIN(IP4_HEADER_SIZE, IP6_HEADER_SIZE))
# define IP_MAX_HEADER_SIZE (MAX(IP4_HEADER_SIZE, IP6_HEADER_SIZE))
# define IP_MAX_PAYLOAD_SIZE (MAX(IP4_MAX_PAYLOAD_SIZE, IP6_MAX_PAYLOAD_SIZE))
# define IP_MIN_PAYLOAD_SIZE (MIN(IP4_MIN_PAYLOAD_SIZE, IP6_MIN_PAYLOAD_SIZE))

# define ICMP_MSG_CONTROL_SIZE (512)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

/* Ping context */

typedef struct ping_context_config_s {
    uint16_t        ident;
    unsigned        max_probes;
    unsigned        timeout_s;      /**< Ignored if ?. Matches `options_t.timeout_secs. Stop pinging after `timeout` seconds. */
    unsigned        linger_s;       /**< Ignored if ?. Matches `options_t.linger`. If ping should exit naturally, wait `linger` seconds more for responses. */
    double          interval_s;     /**< Ignored if ?. Matches `options_t.interval_secs`. Minimum time to wait between probes. */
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

typedef struct ping_context_timers_s {
    struct timespec start_time;
    struct timespec end_time;
    struct timespec last_sent_probe_time;
    struct timespec last_received_probe_time;
} ping_ctx_timers_t;

typedef struct ping_context_stats_s {
    int             last_received_ttl;
    double          rtt_min;
    double          rtt_max;
    double          rtt_avg;
    double          rtt_smean;
} ping_ctx_stats_t;

typedef struct ping_context_s {
    const sock_t    *socket;
    struct {
        const struct sockaddr_storage sockaddr;
        const socklen_t sockaddr_len;
        const char *input_host;
        char resolved_fqdn[NI_MAXHOST];
        char resolved_ip[INET6_ADDRSTRLEN];
    } dest;
    const ping_ctx_config_t config;
    ping_ctx_probes_t probes;
    ping_ctx_timers_t timers;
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

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./auciliary_data.c */

void    parse_msghdr_anciliary_data(pingctx_t *pctx, struct msghdr *msg);
void    parse_iphdr_anciliary_data(pingctx_t *pctx, const uint8_t *recvmsg_buffer);

/* ./size.c */

size_t  get_iphdr_size(const int ai_family);

#endif // PING_IPHDR_H