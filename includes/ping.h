/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2026/06/30 10:25:34 by nplieger         ###   ########.fr       */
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
# include "ping_error.h"
# include "ping_context.h"
# include "ping_io.h"

/* Libc */
# include <signal.h>

# include <sys/types.h>
# include <sys/socket.h>
# include <netdb.h>

# include <unistd.h>
# include <grp.h>
# include <ctype.h>

/* Non libc */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct pingio_s pingio_t;
typedef struct pingctx_s pingctx_t;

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

/* ./ping_loop.c */

exit_codes_t    ping_loop(pingctx_t *pctx, pingio_t *pio);

/* ./ping_address.c */

struct addrinfo build_icmp_addrinfo_hints(const options_t *options);
bool            is_address_routable(const netaddr_t *addr);

/* ./socket.c */

sock_t          build_icmp_socket(const int ai_family);

/* ./socket_options.c */

bool            set_icmp_socket_options(const options_t *config, const sock_t *sock);

/* signal.c */

void            sigint_handler(int signum);
bool            is_interrupted();

/* ./privileges.c */

void            drop_privileges();

/* ./out/\*.c */

void            put_help();
void            put_usage();
void            put_version();

void            put_ping_initialization_message(const pingctx_t *pctx, const pingio_t *pio, const req_t *req);
void            put_ping_request(const pingctx_t *pctx);
void            put_ping_response(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp, const req_t *reference_req);
void            put_ping_statistics(const pingctx_t *pctx, const pingio_t *pio);

char            *pick_icmp_error_diagnostic_msg(const resp_t *resp);
void            dump_icmp_error_src_iphdr(const resp_t *resp);
void            dump_icmp_error_src_icmphdr(const resp_t *resp);

#endif // PING_H