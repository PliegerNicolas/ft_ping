/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 01:13:02 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef PING_H
# define PING_H

# ifndef DEBUG
#  define DEBUG 0
# endif

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Libc */
# include <unistd.h> // FOR: setuid(), getuid(), ...
# include <poll.h> // FOR: poll()...
# include <signal.h> // FOR: signal()...

/* Non libc */

/* Annexe headers */
# include "ping_config.h"
# include "ping_options.h"
# include "ping_icmp.h"
# include "ping_utils.h"
# include "ping_error.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/** @note Maximum time in seconds we would wait for a reply after a ping probe has been sent. */
# define MAX_REPLY_TIMEOUT_S (10)
/** @note Minimum time in milliseconds between sent ping probes. */
# define MIN_INTERVAL_MS (10)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

typedef struct ping_context_s {
    const sock_t    *socket;
    struct {
        const struct sockaddr_storage   addr;
        const socklen_t                 addrlen;
    } dest;
    struct {
        pid_t           ident;
        unsigned        max_packets; /**< Ignored if 0. Matches `config_t.count`. Stop pinging after `max_packets` have been handled. */
        // unsigned        timout_s; /**< Ignored if ?. Matches `config_t.timeout_secs. Stop pinging after `timeout` seconds. */
        unsigned        linger_s; /**< Ignored if ?. Matches `config_t.linger`. If ping should exit naturally, wait `linger` seconds more for responses. */
        unsigned        preload; /**< Ignored if 0. Matches `config_t.preload`. Spams `preload` probes before adopting normal behaviour. */
        // struct timespec timeout_time;
        // struct timespec linger_time;
        const char      *payload_fill_pattern;
    } config;
    struct {
        unsigned    sent;
        // duplicats ?
        unsigned    received;
        unsigned    failed;
        unsigned    timed_out;
    } probes;
    struct {
        size_t  tmin;
        size_t  tmax;
        size_t  tavg;
    } stats;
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

/* Global variables */

extern volatile sig_atomic_t    ping_stop;

/* Functions */

// ping.c

exit_codes_t    ping(const config_t *config);
pingctx_t       init_ping_context(const config_t *config, const sock_t *sock, const struct addrinfo *ai);
exit_codes_t    ping_run(pingctx_t *pctx, int *last_errno);

// privileges.c

void            drop_privileges();

#endif // PING_H