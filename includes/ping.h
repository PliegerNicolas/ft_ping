/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/10 23:36:29 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef PING_H
# define PING_H

# ifndef DEBUG
#  define DEBUG 0
# endif

// _POSIX_C_SOURCE for POSIX (struct timespec, getaddrinfo, etc.)
# ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L
# endif
// _DEFAULT_SOURCE for BSD/Linux (ICMP headers, etc.)
# ifndef _DEFAULT_SOURCE
#  define _DEFAULT_SOURCE
# endif

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Libc */
# include <unistd.h> // FOR: setuid(), getuid(), ...
# include <poll.h> // FOR: poll()...
# include <signal.h> // FOR: signal()...
# include <arpa/inet.h> // FOR: inet_ntop()...
# include <ctype.h> // FOR: isspace()

/* Non libc */

/* Annexe headers */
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

/* *************************************************************************** */
/* *                            GLOBAL VARIABLES                             * */
/* *************************************************************************** */

extern volatile sig_atomic_t    g_stop_probing;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./ping.c */

exit_codes_t    ping(const options_t *config);

/* ./ping_run.c */

exit_codes_t    ping_run(pingctx_t *pctx);

/* ./ping_context.c */

pingctx_t       build_ping_context(const options_t *config, const sock_t *sock, const struct sockaddr *addr, const socklen_t addrlen);
bool            ping_timed_out(const pingctx_t *pctx);
int             ping_linger_time_left_ms(const pingctx_t *pctx);
bool            enough_probes_sent(const pingctx_t *pctx);
void            update_stats(pingctx_t *pctx);

/* signal.c */

void            sigint_handler(int signum);
bool            probing_stopped_manually();

/* ./privileges.c */

void            drop_privileges();

/* ./out/help.c */

void            put_help();

/* ./out/usage.c */

void            put_usage();

/* ./out/version.c */

void            put_version();


/* ./out/ping_report.c */

void            put_ping_init_line(const pingctx_t *pctx);
void            put_ping_reply_line(const pingctx_t *pctx);
void            put_ping_statistics(const pingctx_t *pctx);

/* ./out/dump.c */

void            iphdr_dump(const int ai_family, const uint8_t *iphdr_buffer, const size_t iphdr_buffer_len);

#endif // PING_H