/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   common.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/10 02:39:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 14:25:54 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef COMMON_H
# define COMMON_H

/* *************************************************************************** */
/* *                           FORWARD DECLARATIONS                          * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Project headers */
# include "feature_macros.h"

/* Library headers */
# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>
# include <float.h>
# include <limits.h>

# include <assert.h>
# include <errno.h>

# include <stdlib.h>
# include <string.h>
# include <ctype.h>

# include <sys/socket.h>
# include <netdb.h>
# include <arpa/inet.h>

# include <netinet/ip.h>
# include <netinet/ip6.h>
# include <netinet/ip_icmp.h>
# include <netinet/icmp6.h>

# include <time.h>

# include <stdio.h>

# include <math.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

/* UTILS */

# define MAX(a, b) ((a) > (b) ? (a) : (b))
# define MIN(a, b) ((a) < (b) ? (a) : (b))
# define CLAMP(x, min, max) (MIN(MAX((x), (min)), (max)))

# define CEIL(x) ((int)(x) + ((x) > (int)(x)))
# define FLOOR(x) ((int)(x))

# define TIMESPEC_ZERO ((struct timespec){0})

# ifndef NI_MAXHOST
#  define NI_MAXHOST 1025
# endif

// As defined in <math.h>
# ifndef NAN
#  define NAN (__builtin_nanf (""))
# endif

/* PROTOCOLS */

// - ICMP payload: data after the ICMP header.
// - ICMP message: ICMP header + ICMP payload.
// - ICMP packet: IP header + ICMP message + ICMP payload.

/* Protocol: IPv4 (RFC791) */

# define IP4_HEADER_SIZE (sizeof(struct iphdr))
# define IP4_MAX_PAYLOAD_SIZE (UINT16_MAX - IP4_HEADER_SIZE)

/* Protocols: IPv6 (RFC8200) */

# define IP6_HEADER_SIZE (sizeof(struct ip6_hdr))
# define IP6_MAX_PAYLOAD_SIZE (UINT16_MAX)

/* Protocol: ICMP (RFC792) */

# define ICMP4_HEADER_SIZE (sizeof(struct icmphdr))

# define ICMP4_MAX_PAYLOAD_SIZE (ICMP4_MAX_MESSAGE_SIZE - ICMP4_HEADER_SIZE)
# define ICMP4_MIN_PAYLOAD_SIZE (0)
# define ICMP4_MIN_ERROR_PAYLOAD_SIZE (ICMP4_HEADER_SIZE)
# define ICMP4_MAX_ERROR_PAYLOAD_SIZE (ICMP4_MAX_PAYLOAD_SIZE)

# define ICMP4_MAX_MESSAGE_SIZE (IP4_MAX_PAYLOAD_SIZE)
# define ICMP4_MIN_MESSAGE_SIZE (ICMP4_HEADER_SIZE)
# define ICMP4_MIN_ERROR_MESSAGE_SIZE (ICMP4_HEADER_SIZE + ICMP4_MIN_ERROR_PAYLOAD_SIZE)
# define ICMP4_MAX_ERROR_MESSAGE_SIZE (ICMP4_MAX_MESSAGE_SIZE)

# define IP4_MAX_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_MAX_MESSAGE_SIZE)
# define IP4_MIN_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_HEADER_SIZE)

/* Protocol: ICMPv6 (RFC4443) */

# define ICMP6_HEADER_SIZE (sizeof(struct icmp6_hdr))

# define ICMP6_MAX_PAYLOAD_SIZE (ICMP6_MAX_MESSAGE_SIZE - ICMP6_HEADER_SIZE)
# define ICMP6_MIN_PAYLOAD_SIZE (0)
# define ICMP6_MIN_ERROR_PAYLOAD_SIZE (IP6_HEADER_SIZE)
# define ICMP6_MAX_ERROR_PAYLOAD_SIZE (ICMP6_MAX_PAYLOAD_SIZE)

# define ICMP6_MAX_MESSAGE_SIZE (IP6_MAX_PAYLOAD_SIZE)
# define ICMP6_MIN_MESSAGE_SIZE (ICMP6_HEADER_SIZE + 0)
# define ICMP6_MIN_ERROR_MESSAGE_SIZE (ICMP6_HEADER_SIZE + IP6_HEADER_SIZE)
# define ICMP6_MAX_ERROR_MESSAGE_SIZE (ICMP6_MAX_MESSAGE_SIZE)

# define IP6_MAX_PACKET_SIZE (IP6_HEADER_SIZE + ICMP6_MAX_MESSAGE_SIZE)
# define IP6_MIN_PACKET_SIZE (IP6_HEADER_SIZE + ICMP6_HEADER_SIZE)

/* Protocols: common */

# define ICMP_MIN_HEADER_SIZE (MIN(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))
# define ICMP_MAX_HEADER_SIZE (MAX(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))

# define ICMP_MIN_PAYLOAD_SIZE (MIN(ICMP4_MIN_PAYLOAD_SIZE, ICMP6_MIN_PAYLOAD_SIZE))
# define ICMP_MAX_PAYLOAD_SIZE (MAX(ICMP4_MAX_PAYLOAD_SIZE, ICMP6_MAX_PAYLOAD_SIZE))
# define ICMP_MIN_ERROR_PAYLOAD_SIZE (MIN(ICMP4_MIN_ERROR_PAYLOAD_SIZE, ICMP6_MIN_ERROR_PAYLOAD_SIZE))
# define ICMP_MAX_ERROR_PAYLOAD_SIZE (MAX(ICMP4_MAX_ERROR_PAYLOAD_SIZE, ICMP6_MAX_ERROR_PAYLOAD_SIZE))

# define ICMP_MIN_MESSAGE_SIZE (MIN(ICMP4_MIN_MESSAGE_SIZE, ICMP6_MIN_MESSAGE_SIZE))
# define ICMP_MAX_MESSAGE_SIZE (MAX(ICMP4_MAX_MESSAGE_SIZE, ICMP6_MAX_MESSAGE_SIZE))
# define ICMP_MIN_ERROR_MESSAGE_SIZE (MIN(ICMP4_MIN_ERROR_MESSAGE_SIZE, ICMP6_MIN_ERROR_MESSAGE_SIZE))
# define ICMP_MAX_ERROR_MESSAGE_SIZE (MAX(ICMP4_MAX_ERROR_MESSAGE_SIZE, ICMP6_MAX_ERROR_MESSAGE_SIZE))

# define IP_MIN_PACKET_SIZE (MIN(IP4_MIN_PACKET_SIZE, IP6_MIN_PACKET_SIZE))
# define IP_MAX_PACKET_SIZE (MAX(IP4_MAX_PACKET_SIZE, IP6_MAX_PACKET_SIZE))

# define ICMP_MAX_SEQNUM_VALUE (UINT16_MAX)
# define ICMP_MIN_SEQNUM_VALUE (0)

/* Other */

# define ICMP_MSG_CONTROL_SIZE (512)

/* Option utils */

# define ICMP_INFINITE_MAX_PROBES (0)
# define ICMP_NO_TIMEOUT (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

typedef enum exit_codes_e {
    EC_SUCCESS  = 0,
    EC_NO_REPLY = 1,
    EC_ERROR    = 2,
    EC_USAGE    = 64, // cf. <sysexits.h>
} exit_codes_t;

/** @note Works for `ICMP` and `IP` */
typedef enum uint8_t {
    V4 = 4,
    V6 = 6,
} version_t;

/* * ========================== STRUCTS & UNIONS =========================== * */

typedef struct socket_s {
    int fd;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
} sock_t;

typedef struct netaddr_s {
    struct sockaddr_storage sockaddr;
    socklen_t               sockaddr_len;
} netaddr_t;

/** @note Only includes fields present in both `struct iphdr` and `struct ip6_hdr` */
typedef struct ipXhdr_s {
    version_t   version;
    uint8_t     protocol;
    /** @note Length of the IP header fields extending beyond the base protocol struct (IPv4 options length or total IPv6 extension headers size). */
    size_t      base_length;
    size_t      options_length;
    size_t      payload_length;
    uint8_t     hop_limit;
    uint8_t     type_of_service;
    uint16_t    id;
    uint16_t    checksum;
    uint16_t    fragmentation_offset;
    uint16_t    flags;
    netaddr_t   src;
    netaddr_t   dest;
} ipXhdr_t;

/** @note Only includes fields present in both `struct icmphdr` and `struct icmp6_hdr` */
typedef struct icmpXhdr_s {
    version_t   version;
    uint8_t     type;
    uint8_t     code;
    uint16_t    checksum;
    uint16_t    id;
    uint16_t    seqnum;
    size_t      size;
} icmpXhdr_t;

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* utils/string.c */

bool            is_empty_str(const char *str);
size_t          count_leading_chars(const char *arg, const char c, const size_t max);
char            *split_str_by_char(char *str, const char c);
const char      *strnbrk(const char *s, const char *chars, size_t len);
const char      *strrnws(const char *s, size_t len);
const char      *strrnnws(const char *s, size_t len);
size_t          find_start_of_prev_word(const char *str, const size_t start_idx, const size_t max_lookahead);
void            fill_buffer_with_hex_pattern(uint8_t *buffer, const size_t buffer_len, const char *hex_pattern);

/* utils/int.c */

const char      *parse_int(const char *s, int *out);

/* utils/double.c */

const char      *parse_double(const char *s, double *out);
bool            is_nan(double value);

/* utils/char.c */

bool            is_digit_char(const int c);
bool            is_alpha_char(const int c);
bool            is_hex_char(const int c);
int             to_lower(const int c);

/* utils/hex.c */

uint8_t         hex_char_to_byte(const int c);
const char      *strchr_non_hex(const char *s);
size_t          bytearray_to_hexstr(const uint8_t *bytes, const size_t bytes_len, char *hex_str_buffer, const size_t hex_str_buffer_len);
size_t          hexstr_to_bytearray(const char *hex_str, const size_t hex_str_len, uint8_t *bytes_buffer, const size_t bytes_buffer_len);
void            dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size);

/* utils/time.c */

struct timespec timespec_now(void);
double          timespec_to_ms(struct timespec ts);
struct timespec ms_to_timespec(const double ms);
struct timespec timespec_add(struct timespec left_operand, struct timespec right_operand);
struct timespec timespec_sub(struct timespec left_operand, struct timespec right_operand);
int             timespec_cmp(struct timespec left_operand, struct timespec right_operand);
bool            timespec_expired(const struct timespec expiry_time);

/* utils/rtt.c */

double          calc_cumulative_rtt_avg(const double prev_avg_rtt, const double new_rtt, const size_t count);
double          calc_cumulative_rtt_smean(const double prev_smean, const double new_rtt, const size_t count);
double          calc_rtt_stddev(const double smean, const double mean, const size_t count);

/* utils/net.c */

void            resolve_ip(const int ai_family, const struct sockaddr_storage *addr, char *ip_str, const size_t ip_str_size);
void            resolve_fqdn(const struct sockaddr_storage *addr, const socklen_t addrlen, char *host_str, const size_t host_str_size);
void            netaddr_to_ip(const netaddr_t *netaddr, char *ip_str, const size_t ip_str_size);

/* utils/checksum.c */

uint16_t        compute_checksum(const uint8_t *hex_char_buffer, size_t len);

#endif /* COMMON_H */
