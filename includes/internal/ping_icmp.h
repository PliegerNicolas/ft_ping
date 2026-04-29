/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/30 00:05:11 by nplieger         ###   ########.fr       */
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

/* Annexe headers */
# include "ping_macros.h"
# include "ping_utils.h"
# include "ping_options.h"
# include "ping_context.h"

/* libc */
# include <stdint.h>
# include <stddef.h>

# include <netinet/ip_icmp.h>
# include <netinet/icmp6.h>

# include <sys/types.h>
# include <sys/socket.h>
# include <netdb.h>

# include <sys/time.h>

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