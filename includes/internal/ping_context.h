/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.h                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:58:47 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/15 16:52:09 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_CONTEXT_H
# define PING_CONTEXT_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers */
# include "ping_utils.h"
# include "ping_options.h"
# include "ping_macros.h"
# include "ping_icmp.h"

/* libc */
# include <float.h>

# include <poll.h>
# include <time.h>

/* Non libc */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* RCVD BITMAP */

typedef uint8_t rcvd_bitmap_elem_t;

# define RCVD_TRACKED_PROBES (ICMP_MAX_SEQNUM_VALUE)
# define RCVD_BITMAP_ELEM_BITS (sizeof(rcvd_bitmap_elem_t) * CHAR_BIT)
# define RCVD_BITMAP_SIZE ((RCVD_TRACKED_PROBES + (RCVD_BITMAP_ELEM_BITS - 1)) / (RCVD_BITMAP_ELEM_BITS))

# define RCVD_BITMAP_WRAP(seqnum) ((seqnum) % RCVD_TRACKED_PROBES)
# define RCVD_BITMAP_ARRAY_IDX(seqnum) (RCVD_BITMAP_WRAP(seqnum) / RCVD_BITMAP_ELEM_BITS)
# define RCVD_BITMAP_ELEM_IDX(seqnum) (RCVD_BITMAP_WRAP(seqnum) % RCVD_BITMAP_ELEM_BITS)
# define RCVD_BITMAP_BIT_VALUE(seqnum) (1 << (RCVD_BITMAP_ELEM_IDX(seqnum)))

# define RCVD_BITMAP_BIT_ISSET(rcvd_tbl, seqnum) ((rcvd_tbl)[RCVD_BITMAP_ARRAY_IDX(seqnum)] & RCVD_BITMAP_BIT_VALUE(seqnum))
# define RCVD_BITMAP_BIT_SET(rcvd_tbl, seqnum) ((rcvd_tbl)[RCVD_BITMAP_ARRAY_IDX(seqnum)] |= RCVD_BITMAP_BIT_VALUE(seqnum))

/* UTILS */

# define IS_LIMITED_MODE(pctx) (((struct pingctx_s *)(pctx))->config.params.max_probes > 0)

/* ASSERTS */

# define ASSERT_PCTX(pctx) do { \
    assert(pctx); \
    /* Socket identity */ \
    assert((pctx)->config.socket); \
    assert((pctx)->config.socket->fd >= 0); \
    assert((pctx)->config.socket->ai_family == AF_INET || (pctx)->config.socket->ai_family == AF_INET6); \
    assert((pctx)->config.socket->ai_socktype == SOCK_DGRAM || (pctx)->config.socket->ai_socktype == SOCK_RAW); \
    assert((pctx)->config.socket->ai_protocol == IPPROTO_ICMP || (pctx)->config.socket->ai_protocol == IPPROTO_ICMPV6); \
    /* Destination identity */ \
    assert((pctx)->config.dest.sockaddr_len > 0); \
    /* IO identity */ \
    assert((pctx)->io.pollset); \
    assert((pctx)->io.pollset->fd == (pctx)->config.socket->fd); \
    assert((pctx)->io.pollset->events == POLLIN); \
    assert((pctx)->io.iovec); \
    assert((pctx)->io.iovec->iov_base); \
    assert((pctx)->io.msghdr); \
    assert((pctx)->io.msghdr->msg_iov && (pctx)->io.msghdr->msg_iovlen == 1); \
} while (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct icmpresp_s icmpresp_t;

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

typedef struct pingctx_s {
    const struct {
        const sock_t    *socket;
        netaddr_t       dest;
        struct {
            uint16_t        ident;
            unsigned int    max_probes;         /** Matches `options_t.count`. In other terms: -c, --count */
            unsigned int    timeout_s;          /** Matches `options_t.timeout_secs`. In other terms: -t, --timeout */
            unsigned int    linger_s;           /** Matches `options_t.linger`. In other terms: -l, --linger */
            double          interval_s;         /** Matches `options_t.interval_secs`. In other terms: -i, --interval */
            unsigned int    preload;            /** Matches `options_t.preload`. In other terms: -p, --preload */
            unsigned int    icmp_payload_size;  /** Matches `options_t.size`. In other terms: -s, --size */
            const char      *hex_pattern;       /** Matches `options_t.pattern`. In other terms: -P, --pattern */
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
            const char  *input_host;
            char        fqdn[NI_MAXHOST];
            char        ip[INET6_ADDRSTRLEN];
        } host_info;
        struct {
            size_t  sent;
            size_t  received;
            size_t  duplicats;
            size_t  invalid;
        } probes;
        struct {
            struct timespec start_time;
            struct timespec last_sent_probe_time;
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
        rcvd_bitmap_elem_t  rcvd_bitmap[RCVD_BITMAP_SIZE];
        // We could store send timespecs here but too much effort for a third imperfect fallback solution.
    } history;
    struct {
        uint8_t             recvbuf[ICMP_MAX_PACKET_SIZE];
        uint16_t            ctrlbuf[ICMP_MSG_CONTROL_SIZE];
        struct pollfd       *pollset;
        struct iovec        *iovec;
        struct msghdr       *msghdr;
    } io;
} pingctx_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./ping_context.c */

pingctx_t       build_ping_context(const options_t *config, const sock_t *sock, const netaddr_t *netaddr);

struct timespec get_global_timeout_expiry_time(const pingctx_t *pctx);
struct timespec get_global_timeout_remaining_time(const pingctx_t *pctx);
bool            has_global_timeout_elapsed(const pingctx_t *pctx);
struct timespec get_current_interval_expiry_time(const pingctx_t *pctx);
struct timespec get_current_interval_remaining_time(const pingctx_t *pctx);
bool            has_current_interval_elapsed(const pingctx_t *pctx);
struct timespec get_linger_expiry_time(const pingctx_t *pctx);
struct timespec get_linger_remaining_time(const pingctx_t *pctx);
bool            has_linger_window_elapsed(const pingctx_t *pctx);

bool            is_preloaded(const pingctx_t *pctx);
bool            has_response_been_processed(const pingctx_t *pctx, const uint16_t seqnum);
bool            has_sent_at_least_one_probe(const pingctx_t *pctx);
bool            has_sent_all_probes(const pingctx_t *pctx);
bool            has_received_at_least_one_response(const pingctx_t *pctx);
bool            has_received_all_responses(const pingctx_t *pctx);
bool            supports_rcvd_timestamps(const pingctx_t *pctx);

double          calc_packet_loss_percentage(const pingctx_t *pctx);
void            upsert_rtt(pingctx_t *pctx, const icmpresp_t *icmpresp);

#endif // PING_CONTEXT_H