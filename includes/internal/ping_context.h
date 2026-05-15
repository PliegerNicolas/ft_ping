/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.h                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:58:47 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/15 23:15:53 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_CONTEXT_H
# define PING_CONTEXT_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers */
# include "ping_macros.h"
# include "ping_options.h"
# include "ping_io.h"

/* libc */
# include <time.h>
# include <unistd.h>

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
} while (0)

# define ASSERT_PIO(pio) do { \
    assert(pio); \
    /* Socket identity */ \
    assert((pio)->socket); \
    assert((pio)->socket->fd >= 0); \
    assert((pio)->socket->ai_family == AF_INET || (pio)->socket->ai_family == AF_INET6); \
    assert((pio)->socket->ai_socktype == SOCK_DGRAM || (pio)->socket->ai_socktype == SOCK_RAW); \
    assert((pio)->socket->ai_protocol == IPPROTO_ICMP || (pio)->socket->ai_protocol == IPPROTO_ICMPV6); \
    /* Destination identity */ \
    assert((pio)->dest.input_host); \
    assert((pio)->dest.addr); \
    assert((pio)->dest.addr->sockaddr_len > 0); \
    /* IO identity */ \
    assert((pio)->pollset.fd == (pio)->socket->fd); \
    assert((pio)->pollset.events == POLLIN); \
    assert((pio)->iovec[0].iov_base); \
    assert((pio)->msghdr.msg_iov == (pio)->iovec); \
    assert((pio)->msghdr.msg_iovlen == 1); \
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
} pingctx_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./ping_context.c */

pingctx_t   build_ping_context(const options_t *options);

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
bool            has_sent_at_least_one_probe(const pingctx_t *pctx);
bool            has_sent_all_probes(const pingctx_t *pctx);
bool            has_received_at_least_one_response(const pingctx_t *pctx);
bool            has_received_all_responses(const pingctx_t *pctx);
bool            supports_rcvd_timestamps(const pingctx_t *pctx);
double          calc_packet_loss_percentage(const pingctx_t *pctx);
void            upsert_rtt(pingctx_t *pctx, const resp_t *resp);

#endif // PING_CONTEXT_H