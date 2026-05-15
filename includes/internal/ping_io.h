/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_io.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:58:47 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/16 00:10:15 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_IO_H
# define PING_IO_H

// _POSIX_C_SOURCE for POSIX (struct timespec, getaddrinfo, etc.)
# ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L
# endif

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers */
# include "ping_options.h"

/* libc */
# include <poll.h>

# include <sys/types.h>
# include <sys/socket.h>
# include <netdb.h>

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

/* ASSERTS */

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

# define ASSERT_REQUEST(req) do { \
    assert(req); \
    assert((req)->length >= ICMP_MIN_MESSAGE_SIZE && (req)->length <= ICMP_MAX_MESSAGE_SIZE); \
    assert((req)->map.icmp.header); \
    assert((req)->ops.init); \
    assert((req)->ops.upsert); \
} while (0)

# define ASSERT_RESPONSE(resp) do { \
    assert(resp); \
    assert((resp)->ops.clear); \
    assert((resp)->ops.process); \
    assert((resp)->ops.is_valid); \
    assert((resp)->ops.is_authentic); \
    assert((resp)->ops.is_duplicate); \
} while (0)

# define ASSERT_PROCESSED_RESPONSE(resp) do { \
    ASSERT_RESPONSE(resp); \
    assert(resp); \
    assert((resp)->buffer && *(resp->buffer)); \
    assert((resp)->icmp_packet_length >= ICMP_MIN_PACKET_SIZE && (resp)->icmp_packet_length <= ICMP_MAX_PACKET_SIZE); \
    assert((resp)->icmp_message_length >= ICMP_MIN_MESSAGE_SIZE && (resp)->icmp_message_length <= ICMP_MAX_MESSAGE_SIZE); \
    assert((resp)->map.icmp.header); \
} while (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct pingctx_s pingctx_t;

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

typedef struct pingio_s {
    uint8_t             recvbuf[ICMP_MAX_PACKET_SIZE];
    uint16_t            ctrlbuf[ICMP_MSG_CONTROL_SIZE];
    rcvd_bitmap_elem_t  rcvd_bitmap[RCVD_BITMAP_SIZE];

    const sock_t        *socket;
    struct pollfd       pollset;
    struct iovec        iovec[1];
    struct msghdr       msghdr;

    struct {
        const netaddr_t *addr;
        const char      *input_host;
        char            ip[INET6_ADDRSTRLEN];
        char            fqdn[NI_MAXHOST];
    } dest;
} pingio_t;

typedef struct  request_s {
    uint8_t buffer[ICMP_MAX_MESSAGE_SIZE];
    size_t  length;
    struct {
        // We let the kernel handle the IP header for the outgoing ICMP requests.
        struct {
            uint8_t *header;
            uint8_t *payload;
            uint8_t *payload_timespec;
            uint8_t *payload_pattern;
        } icmp;
    } map;
    struct {
        void    (*init)(struct request_s *self, const pingctx_t *pctx);
        void    (*upsert)(struct request_s *self);
        bool    (*send_next_probe)(struct request_s *self, pingctx_t *pctx, const pingio_t *pio);
    } ops;
} req_t;

typedef struct response_s {
    uint8_t (*buffer)[ICMP_MAX_PACKET_SIZE];
    size_t  icmp_packet_length;
    size_t  icmp_message_length;
    struct {
        struct {
            uint8_t *header;
            uint8_t *extension_headers;
        } ip;
        struct {
            uint8_t *header;
            uint8_t *payload;
            uint8_t *payload_timespec;
            uint8_t *payload_pattern;
        } icmp;
    } map;
    struct {
        bool    (*process)(struct response_s *self, uint8_t (*rcvd_buffer)[ICMP_MAX_PACKET_SIZE], const size_t rcvd_bytes);
        bool    (*is_valid)(const struct response_s *self);
        bool    (*is_authentic)(const struct response_s *self);
        bool    (*is_duplicate)(const struct response_s *self);
        void    (*clear)(struct response_s *self);
    } ops;
    struct {
        bool    is_valid;
        bool    is_authentic;
        bool    is_duplicate;
        struct {
            struct timespec sent_time;
            struct timespec rcvd_time;
        } timers;
    } state;
} resp_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./ping_io.c */

struct addrinfo build_icmp_addrinfo_hints(const options_t *options);
void            init_ping_io(pingio_t *pio, const sock_t *socket, const char *input_host, const netaddr_t *dest);

/* io/request.c */

void            set_request_ops(req_t *req, const sock_t *socket);

/* io/response.c */

void            set_response_ops(resp_t *resp, const sock_t *socket);

#endif // PING_IO_H