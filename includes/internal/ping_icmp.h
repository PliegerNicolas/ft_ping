/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 17:21:05 by nplieger         ###   ########.fr       */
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
# include "ping_ip.h"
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

/* ASSERTS */

# define ASSERT_ICMPMSG(icmpmsg) do { \
    assert(icmpmsg); \
    assert((icmpmsg)->buffer); \
    assert((icmpmsg)->length >= ICMP_MIN_MESSAGE_SIZE && (icmpmsg)->length <= ICMP_MAX_MESSAGE_SIZE); \
    assert((icmpmsg)->overlay.header); \
    assert((icmpmsg)->overlay.payload); \
} while (0)

# define ASSERT_ICMPRESP(icmpresp) do { \
    assert(icmpresp); \
    assert((icmpresp)->body); \
    assert((icmpresp)->length >= ICMP_MIN_MESSAGE_SIZE && (icmpresp)->length <= ICMP_MAX_MESSAGE_SIZE); \
    assert((icmpresp)->overlay.header); \
    assert((icmpresp)->overlay.payload); \
} while (0)

# define ASSERT_ICMPHDR(icmphdr) do { \
    assert(icmphdr); \
    assert((icmphdr)->header_len == ICMP_MIN_HEADER_SIZE || (icmphdr)->header_len == ICMP_MAX_HEADER_SIZE); \
} while (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct pingctx_s    pingctx_t;

/* * ================================ ENUMS ================================ * */

/* * =============================== UNIONS ================================ * */

union icmphdr_u {
    struct icmphdr      v4;
    struct icmp6_hdr    v6;
};

/* * =============================== STRUCTS =============================== * */

/* ICMP request */

typedef struct icmphdr_s {
    union icmphdr_u header;
    size_t          header_len;
} icmphdr_t;

typedef struct icmpmsg_s {
    uint8_t     buffer[ICMP_MAX_MESSAGE_SIZE];
    size_t      length;
    struct {
        uint8_t *header;
        size_t  header_len;
        uint8_t *payload;
        uint8_t *payload_timestamp;
        uint8_t *payload_pattern;   
    } overlay;
} icmpmsg_t;

typedef struct icmpresp_s {
    uint8_t     *body;
    size_t      length;
    struct {
        uint8_t *header;
        size_t  header_len;
        uint8_t *payload;
        uint8_t *payload_timestamp;
        uint8_t *payload_pattern;
    } overlay;
    struct {
        struct timespec sent_time;
        struct timespec rcvd_time;
    } timers;
    struct {
        /** @brief Specifies if the ICMP response can safely be processed. */
        bool    is_well_formed;
        /** @brief Specifies if the ICMP response belongs to the current ping session. */
        bool    is_authentic;
        bool    is_duplicate;
    } state;
    struct {
        uint8_t hop_limit;
    } netinfo;
} icmpresp_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./checksum.c */

uint16_t        compute_checksum(const uint8_t *buffer, size_t len);
bool            validate_checksum(const pingctx_t *pctx, const icmpresp_t *icmpresp);

/* ./msg.c */

void            init_icmpmsg(const pingctx_t *pctx, icmpmsg_t *icmpmsg);
void            upsert_icmpmsg(const pingctx_t *pctx, icmpmsg_t *msg);
uint16_t        extract_icmp_seqnum_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg);
uint16_t        extract_icmp_ident_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg);
uint8_t         extract_icmp_code_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg);
uint8_t         extract_icmp_type_from_icmpmsg(const pingctx_t *pctx, const icmpmsg_t *icmpmsg);
bool            is_echo_reply(const pingctx_t *pctx, const icmpresp_t *icmpresp);


/* ./header.c */

size_t          infer_icmphdr_size(const int ai_family);

/* ./resp.c */

icmpresp_t      build_icmpresp(const pingctx_t *pctx, uint8_t *icmpresp_body, const size_t icmpresp_length);
void            validate_icmpresp(const pingctx_t *pctx, const icmpmsg_t *ref_icmpmsg, icmpresp_t *icmpresp);
uint16_t        extract_icmp_seqnum_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp);
uint16_t        extract_icmp_ident_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp);
uint8_t         extract_icmp_code_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp);
uint8_t         extract_icmp_type_from_icmpresp(const pingctx_t *pctx, const icmpresp_t *icmpresp);
bool            is_echo_reply(const pingctx_t *pctx, const icmpresp_t *icmpresp);
bool            is_unsolicited_reply(const pingctx_t *pctx, const icmpresp_t *icmpresp);

#endif // PING_ICMP_H