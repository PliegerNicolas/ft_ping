/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/01 00:09:26 by nplieger         ###   ########.fr       */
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

/* Annexe headers */
# include "ping_options.h"
# include "ping_context.h"
# include "ping_error.h"
# include "ping_icmp.h"
# include "ping_iphdr.h"

/* Libc */
# include <signal.h>

# include <sys/types.h>
# include <sys/socket.h>
# include <netdb.h>

# include <unistd.h>
# include <ctype.h>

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

/* *************************************************************************** */
/* *                            GLOBAL VARIABLES                             * */
/* *************************************************************************** */

extern volatile sig_atomic_t    g_stop_probing;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./ping.c */

exit_codes_t    ping(const options_t *config);

/* ./ping_host.c */

exit_codes_t    ping_host(pingctx_t *pctx);

/* ./ping_context.c */

pingctx_t       build_ping_context(const options_t *config, const sock_t *sock, const struct sockaddr *addr, const socklen_t addrlen);
struct timespec get_remaining_timeout_time(const pingctx_t *pctx);
struct timespec get_remaining_probe_interval_time(const pingctx_t *pctx);
struct timespec get_remaining_probe_linger_time(const pingctx_t *pctx);
bool            has_sent_enough_probes(const pingctx_t *pctx);
bool            has_received_all_probes(const pingctx_t *pctx);
bool            is_preloaded(const pingctx_t *pctx);
bool            has_timeout_elapsed(const pingctx_t *pctx);
bool            has_probe_interval_elapsed(const pingctx_t *pctx);
bool            has_probe_linger_elapsed(const pingctx_t *pctx);
void            calc_rtt(pingctx_t *pctx);


/* ./socket.c */

sock_t          build_icmp_socket(const int ai_family);

/* ./socket_options.c */

bool            set_icmp_socket_options(const options_t *config, const sock_t *sock);
/* signal.c */

void            sigint_handler(int signum);
bool            is_interrupted();

/* ./privileges.c */

void            drop_privileges();

/* ./out/help.c */

void            put_help();

/* ./out/usage.c */

void            put_usage();

/* ./out/version.c */

void            put_version();


/* ./out/ping_report.c */

void            put_ping_init_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg);
void            put_ping_send_line(const pingctx_t *pctx);
void            put_ping_reply_line(const pingctx_t *pctx, const icmpmsg_t *icmpmsg);
void            put_ping_statistics(const pingctx_t *pctx);

/* ./out/dump.c */

// void            dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size);

#endif // PING_H