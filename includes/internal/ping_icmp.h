/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/30 23:55:29 by nplieger         ###   ########.fr       */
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

/** @param ai_family as `int` */
# define IS_ICMPV4(ai_family) ((int)((ai_family) == AF_INET))
/** @param ai_family as `int` */
# define IS_ICMPV6(ai_family) ((int)((ai_family) == AF_INET6))

/** @param icmpmsg_ptr as `icmpmsg_t *` */
# define INTERPRET_ICMPMSG_HEADER(icmpmsg_ptr) ((icmphdr_t *)(((icmpmsg_t *)(icmpmsg_ptr))->buffer))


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
    uint8_t buffer[ICMP_MAX_MESSAGE_SIZE];
    size_t  header_len;
    size_t  length;
    struct {
        uint8_t *header;
        uint8_t *payload;
        uint8_t *payload_timestamp;
        uint8_t *payload_pattern;   
    } overlay;
} icmpmsg_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./checksum.c */

uint16_t    compute_checksum(const uint8_t *buffer, size_t len);

/* ./msg.c */

icmpmsg_t   init_icmpmsg(const pingctx_t *pctx);
void        upsert_icmpmsg(const pingctx_t *pctx, icmpmsg_t *msg);

/* ./icmp_response_parser.c */

exit_codes_t    parse_icmp_echo_response(pingctx_t *pctx, const icmpmsg_t *icmpmsg_bldr, const uint8_t *icmp_msg, const size_t icmp_msg_len);

#endif // PING_ICMP_H