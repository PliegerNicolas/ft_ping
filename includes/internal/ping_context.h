/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.h                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:58:47 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/30 21:55:43 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_CONTEXT_H
# define PING_CONTEXT_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers */
# include "ping_utils.h"
# include "ping_macros.h"

/* libc */
# include <float.h>

# include <poll.h>
# include <time.h>

/* Non libc */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

typedef struct pingctx_s {
    const struct {
        const sock_t    *socket;
        struct {
            struct sockaddr_storage sockaddr;
            socklen_t               sockaddr_len;
            const char              *input_host;
        } dest;
        struct {
            uint16_t    ident;
            unsigned    max_probes;         /** Matches `options_t.count`. In other terms: -c, --count */
            unsigned    timeout_s;          /** Matches `options_t.timeout_secs`. In other terms: -t, --timeout */
            unsigned    linger_s;           /** Matches `options_t.linger`. In other terms: -l, --linger */
            double      interval_s;         /** Matches `options_t.interval_secs`. In other terms: -i, --interval */
            unsigned    preload;            /** Matches `options_t.preload`. In other terms: -p, --preload */
            int         icmp_payload_size;  /** Matches `options_t.size`. In other terms: -s, --size */
            const char  *hex_pattern;       /** Matches `options_t.pattern`. In other terms: -P, --pattern */
        } params;
        union {
            uint8_t modes;  // Access all bitmask flags at once.
            struct {        // Or access them per value.
                uint8_t mode_verbose:1;
                uint8_t mode_flood:1;
                uint8_t mode_numeric:1;
            };
        };
    } config;
    struct {
        struct {
            char    fqdn[NI_MAXHOST];
            char    ip[INET6_ADDRSTRLEN];
        } host_info;
        struct {
            size_t  sent;
            size_t  received;
            size_t  timed_out;
            // size_t  failed;
        } probes;
        struct {
            struct timespec start_time;
            struct timespec end_time;
            struct timespec last_sent_probe_time;
            struct timespec last_received_probe_time;
        } timers;
        struct {
            int     last_received;
            double  min;
            double  max;
            double  avg;
            double  smean;
        } rtt;
    } state;
    struct {
        struct pollfd   pollset;
        struct iovec    iov;
        struct msghdr   msg;
        uint8_t         recvbuf[ICMP_MAX_MESSAGE_SIZE];
        uint8_t         ctrlbuf[ICMP_MSG_CONTROL_SIZE];
        // icmpmsg_t       icmpmsg_bldr;
    } io;
} pingctx_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

#endif // PING_CONTEXT_H