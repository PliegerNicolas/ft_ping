/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   root.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 04:08:37 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef ROOT_H
# define ROOT_H

/* *************************************************************************** */
/* *                           FORWARD DECLARATIONS                          * */
/* *************************************************************************** */

typedef struct pingio_s pingio_t;
typedef struct pingctx_s pingctx_t;

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Project headers */
# include "feature_macros.h"
# include "internal/common.h"
# include "internal/error.h"
# include "internal/config.h"
# include "internal/io.h"
# include "internal/context.h"

/* Library headers */
# include <assert.h>
# include <signal.h>
# include <sys/types.h>
# include <sys/socket.h>
# include <netdb.h>
# include <unistd.h>
# include <grp.h>
# include <ctype.h>
# include <arpa/inet.h>
# include <linux/errqueue.h>
#include <linux/capability.h>
#include <sys/syscall.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/* * ========================== STRUCTS & UNIONS =========================== * */

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ping.c */
exit_codes_t    ping(const struct config_s *cfg);

/* ping_loop.c */
exit_codes_t    ping_loop(pingctx_t *pctx, pingio_t *pio);

/* ping_address.c */
struct addrinfo build_icmp_addrinfo_hints(const struct config_s *cfg);
int             probe_route(const netaddr_t *dest);

/* io/error_queue.c */
int             receive_icmp_error_queue(pingctx_t *pctx, const pingio_t *pio);

/* io/socket.c */
sock_t          build_icmp_socket(const int ai_family);
bool            set_icmp_socket_options(const struct config_s *cfg, const sock_t *sock);

/* signal.c */
void            sigint_handler(int signum);
bool            is_interrupted(void);

/* privileges.c */
void            drop_privileges(void);

/* out/\*.c */
void            put_help(void);
void            put_usage(void);
void            put_version(void);
void            put_ping_initialization_message(const pingctx_t *pctx, const pingio_t *pio, const req_t *req);
void            put_ping_request(const pingctx_t *pctx);
void            put_ping_response(const pingctx_t *pctx, const pingio_t *pio, const resp_t *resp, const req_t *reference_req);
void            put_ping_queued_icmp_error(const pingctx_t *pctx, const pingio_t *pio, const struct sock_extended_err *ee, const uint8_t *quoted_icmp_msg, const size_t quoted_icmp_msg_length);
void            put_ping_statistics(const pingctx_t *pctx, const pingio_t *pio);
char            *pick_icmp_error_diagnostic_msg_by_type(const int ai_family, const int type, const int code);
void            put_icmp_error_diagnostic_msg(const int ai_family, const int type, const int code, const uint32_t info);
void            dump_icmp_error_src_iphdr(const resp_t *resp);
void            dump_icmp_error_src_icmphdr(const resp_t *resp);

#endif /* ROOT_H */
