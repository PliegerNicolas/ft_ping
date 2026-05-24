/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_io.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:58:47 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/23 19:15:19 by nplieger         ###   ########.fr       */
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

/* ASSERTS */

/* SOCKET */
# define ASSERT_SOCKET(socket) do { \
    assert(socket); \
    assert((socket)->fd >= 0); \
    assert((socket)->ai_family == AF_INET || (socket)->ai_family == AF_INET6); \
    assert((socket)->ai_socktype == SOCK_DGRAM || (socket)->ai_socktype == SOCK_RAW); \
    assert((socket)->ai_protocol == IPPROTO_ICMP || (socket)->ai_protocol == IPPROTO_ICMPV6); \
} while (0)

/* PIO */

# define ASSERT_UNINITIALIZED_PIO(pio) do { \
    assert(pio); \
} while (0)

# define ASSERT_PIO(pio) do { \
    assert(pio); \
    /* Socket identity */ \
    ASSERT_SOCKET((pio)->socket); \
    /* Destination identity */ \
    assert((pio)->dest.input_host); \
    assert((pio)->dest.addr); \
    assert((pio)->dest.addr->sockaddr_len > 0); \
    /* IO identity */ \
    assert((pio)->pollset.fd == (pio)->socket->fd); \
    assert((pio)->pollset.events == POLLIN); \
    assert((pio)->iovec[0].iov_base && (pio)->iovec[0].iov_base == &(pio)->recv_buffer); \
    assert((pio)->msghdr.msg_iov == (pio)->iovec); \
    assert((pio)->msghdr.msg_iovlen == 1); \
    /* Operations */ \
    assert((pio)->ops.init); \
    assert((pio)->ops.mark_received); \
    assert((pio)->ops.already_received); \
} while (0)

/* REQUEST */

# define ASSERT_UNINITIALIZED_REQUEST(req) do { \
    assert(req); \
    /* Operations */ \
    assert((req)->ops.init); \
    assert((req)->ops.upsert); \
    assert((req)->ops.send); \
    assert((req)->ops.parse_icmphdr); \
} while (0)

# define ASSERT_REQUEST(req) do { \
    assert(req); \
    /* Buffer */ \
    assert((req)->length >= ICMP_MIN_MESSAGE_SIZE && (req)->length <= ICMP_MAX_MESSAGE_SIZE); \
    /* Map */ \
    assert((req)->map.icmp.header); \
    /* Operations */ \
    assert((req)->ops.init); \
    assert((req)->ops.upsert); \
    assert((req)->ops.send); \
    assert((req)->ops.parse_icmphdr); \
} while (0)

/* RESPONSE */

# define ASSERT_UNINITIALIZED_RESPONSE(resp) do { \
    assert(resp); \
    /* Operations */ \
    assert((resp)->ops.process); \
    assert((resp)->ops.clear); \
    assert((resp)->ops.is_well_formed); \
    assert((resp)->ops.is_solicited); \
    assert((resp)->ops.has_echo_reply_type); \
    assert((resp)->ops.has_solicited_reply_type); \
    assert((resp)->ops.parse_iphdr); \
    assert((resp)->ops.parse_icmphdr); \
} while (0)

# define ASSERT_RESPONSE(resp) do { \
    assert(resp); \
    /* Buffer */ \
    assert((resp)->buffer); \
    assert((resp)->ip_packet_length >= IP_MIN_PACKET_SIZE && (resp)->ip_packet_length <= IP_MAX_PACKET_SIZE); \
    assert((resp)->icmp_message_length >= ICMP_MIN_MESSAGE_SIZE && (resp)->icmp_message_length <= ICMP_MAX_MESSAGE_SIZE); \
    /* Map */ \
    assert((resp)->map.icmp.header); \
    /* Timers */ \
    /* Operations */ \
    assert((resp)->ops.process); \
    assert((resp)->ops.clear); \
    assert((resp)->ops.is_well_formed); \
    assert((resp)->ops.is_solicited); \
    assert((resp)->ops.has_echo_reply_type); \
    assert((resp)->ops.has_solicited_reply_type); \
    assert((resp)->ops.parse_iphdr); \
    assert((resp)->ops.parse_icmphdr); \
} while (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct pingctx_s pingctx_t;
typedef struct pingio_s pingio_t;

/* * ================================ ENUMS ================================ * */

typedef enum {
    IS_SOLICITED = 0,
    IS_SOLICITED_ERROR = 1,
    IS_UNSOLICITED = 2,
} solicitation_t;

typedef enum {
    IS_WELL_FORMED = 0,
    IS_MAL_FORMED = 1,
    IS_CORRUPTED = 2,
} validity_t;

/* * =============================== STRUCTS =============================== * */

typedef uint8_t icmp_payload_buffer_t[ICMP_MAX_PAYLOAD_SIZE];
typedef uint8_t icmp_message_buffer_t[ICMP_MAX_MESSAGE_SIZE];
typedef uint8_t ip_packet_buffer_t[IP_MAX_PACKET_SIZE];

typedef struct  request_s {
    icmp_message_buffer_t   buffer;
    size_t                  length;
    struct {
        // We let the kernel handle the IP header for the outgoing ICMP requests.
        struct {
            uint8_t *header;
            uint8_t *payload_start;
            uint8_t *payload_timespec;
            uint8_t *payload_pattern;
            uint8_t *payload_end;
        } icmp;
    } map;
    struct {
        void        (*clear)(struct request_s *self);
        bool        (*init)(struct request_s *self, const pingctx_t *pctx);
        void        (*upsert)(struct request_s *self);
        bool        (*send)(const struct request_s *self, pingctx_t *pctx, const pingio_t *pio);
        icmpXhdr_t  (*parse_icmphdr)(const uint8_t *icmp_msg, const size_t icmp_msg_length);
    } ops;
} req_t;

typedef struct response_s {
    ip_packet_buffer_t  *buffer; // To `uint8_t[ICMP_MAX_PACKET_SIZE]`.
    size_t              ip_packet_length;
    size_t              icmp_message_length;
    struct {
        struct {
            uint8_t *header;
            uint8_t *extension_headers;
        } ip;
        struct {
            uint8_t *header;
            uint8_t *payload_start;
            struct {
                uint8_t *timespec;
                uint8_t *pattern;
            } success_payload;
            struct {
                uint8_t *src_iphdr;
                uint8_t *src_ip_extension_headers;
                uint8_t *src_icmphdr;
            } error_payload;
            uint8_t *payload_end;
        } icmp;
    } map;
    struct {
        struct timespec sent_time;
        struct timespec rcvd_time;
    } timers;
    struct {
        bool            is_duplicate;
        uint8_t         hop_limit;
        struct timespec packet_rcvd_time;
    } ancillary_data;
    struct {
        // No init.
        void            (*clear)(struct response_s *self);
        void            (*process)(struct response_s *self, ip_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes);
        validity_t      (*is_well_formed)(const struct response_s *self, const req_t *reference_req);
        solicitation_t  (*is_solicited)(const struct response_s *self, const req_t *reference_req);
        bool            (*has_echo_reply_type)(const struct response_s *self);
        bool            (*has_solicited_reply_type)(const struct response_s *self);
        validity_t      (*is_well_formed_icmphdr)(const uint8_t *icmp_msg, const size_t icmp_msg_length, const uint16_t *last_req_seqnum);
        validity_t      (*is_well_formed_iphdr)(const uint8_t *ip_packet, const size_t ip_packet_len);
        icmpXhdr_t      (*parse_icmphdr)(const uint8_t *icmp_msg, const size_t icmp_msg_length);
        ipXhdr_t        (*parse_iphdr)(const uint8_t *ip_packet, const size_t ip_packet_len);
    } ops;
} resp_t;

typedef struct pingio_s {
    icmp_message_buffer_t   recv_buffer;
    uint16_t                ctrl_buffer[ICMP_MSG_CONTROL_SIZE];
    rcvd_bitmap_elem_t      rcvd_bitmap[RCVD_BITMAP_SIZE];

    const sock_t            *socket;
    struct pollfd           pollset;
    struct iovec            iovec[1];
    struct msghdr           msghdr;

    struct {
        const netaddr_t *addr;
        const char      *input_host;
        char            ip[INET6_ADDRSTRLEN];
        char            fqdn[NI_MAXHOST];
    } dest;
    struct {
        void    (*init)(struct pingio_s *self, const sock_t *socket, const netaddr_t *dest_addr, const char *input_host);
        void    (*mark_received)(struct pingio_s *self, const resp_t *resp);
        bool    (*already_received)(const struct pingio_s *self, const resp_t *resp);
    } ops;
} pingio_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./ping_io.c */

pingio_t        new_ping_io();

/* io/icmp */

validity_t      is_well_formed_icmpV4_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_len, const uint16_t *last_req_seqnum);
validity_t      is_well_formed_icmpV6_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_len, const uint16_t *last_req_seqnum);
icmpXhdr_t      parse_icmpV4_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_length);
icmpXhdr_t      parse_icmpV6_hdr(const uint8_t *icmp_msg, const size_t icmp_msg_length);

/* io/ip */

validity_t      is_well_formed_ipV4_hdr(const uint8_t *ip_packet, const size_t ip_packet_len);
validity_t      is_well_formed_ipV6_hdr(const uint8_t *ip_packet, const size_t ip_packet_len);
ipXhdr_t        parse_ipV4_hdr(const uint8_t *ip_packet, const size_t ip_packet_len);
ipXhdr_t        parse_ipV6_hdr(const uint8_t *ip_packet, const size_t ip_packet_len);

/* io/ancillary_data.c */

void            parse_msghdr_anciliary_data(pingio_t *pio, resp_t *resp);

/* io/request.c + io/request/ */

void            clear_request(struct request_s *self);
bool            init_icmpV4_request(struct request_s *self, const pingctx_t *pctx);
bool            init_icmpV6_request(struct request_s *self, const pingctx_t *pctx);
void            upsert_icmpV4_request(struct request_s *self);
void            upsert_icmpV6_request(struct request_s *self);
bool            send_request(const struct request_s *self, pingctx_t *pctx, const pingio_t *pio);

req_t           new_request(const sock_t *socket);

/* io/response.c + io/response/ */

void            clear_response(struct response_s *self);
void            process_ipV4_response(struct response_s *self, ip_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes);
void            process_ipV6_response(struct response_s *self, ip_packet_buffer_t *rcvd_buffer, const size_t rcvd_bytes);
bool            has_icmpV4_echo_reply_type(const struct response_s *self);
bool            has_icmpV6_echo_reply_type(const struct response_s *self);
bool            has_icmpV4_solicited_reply_type(const struct response_s *self);
bool            has_icmpV6_solicited_reply_type(const struct response_s *self);
validity_t      is_well_formed_ipVx_response(const struct response_s *self, const req_t *reference_req);
solicitation_t  is_solicited_icmpV4_response(const struct response_s *self, const req_t *reference_req);
solicitation_t  is_solicited_icmpV6_response(const struct response_s *self, const req_t *reference_req);

resp_t          new_response(const sock_t *socket);

#endif // PING_IO_H