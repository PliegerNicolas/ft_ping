/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_utils.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/10 02:39:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 14:25:54 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_UTILS_H
# define PING_UTILS_H

// _POSIX_C_SOURCE for POSIX (struct timespec, getaddrinfo, etc.)
# ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L
# endif

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */
# include "ping_macros.h"

/* Libc */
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
# include <sys/socket.h>
# include <netdb.h>
# include <arpa/inet.h>

# include <time.h>

# include <stdio.h>

# include <math.h>

/* Non libc */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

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

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/** @note Works for `ICMP` and `IP` */
typedef enum uint8_t {
    V4 = 4,
    V6 = 6,
} version_t;

/* * =============================== STRUCTS =============================== * */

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
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./string.c */

bool            is_empty_str(const char *str);
size_t          count_leading_chars(const char *arg, const char c, const size_t max);
char            *split_str_by_char(char *str, const char c);
const char      *strnbrk(const char *s, const char *chars, size_t len);
const char      *strrnws(const char *s, size_t len);
const char      *strrnnws(const char *s, size_t len);
size_t          find_start_of_prev_word(const char *str, const size_t start_idx, const size_t max_lookahead);
void            fill_buffer_with_hex_pattern(uint8_t *buffer, const size_t buffer_len, const char *hex_pattern);

/* ./int.c */

const char      *parse_int(const char *s, int *out);

/* ./double.c */

const char      *parse_double(const char *s, double *out);
bool            is_nan(double value);

/* ./char.c */

bool            is_digit_char(const int c);
bool            is_alpha_char(const int c);
bool            is_hex_char(const int c);
int             to_lower(const int c);
uint8_t         hex_char_to_byte(const int c);

/* ./hex.c */

const char      *strchr_non_hex(const char *s);
size_t          bytearray_to_hexstr(const uint8_t *bytes, const size_t bytes_len, char *hex_str_buffer, const size_t hex_str_buffer_len);
size_t          hexstr_to_bytearray(const char *hex_str, const size_t hex_str_len, uint8_t *bytes_buffer, const size_t bytes_buffer_len);
void            dump_buffer_as_hex(const uint8_t *buffer, const size_t buffer_len, const size_t group_size);

/* ./time.c */

struct timespec timespec_now();
double          timespec_to_ms(struct timespec ts);
struct timespec ms_to_timespec(const double ms);
struct timespec timespec_add(struct timespec left_operand, struct timespec right_operand);
struct timespec timespec_sub(struct timespec left_operand, struct timespec right_operand);
int             timespec_cmp(struct timespec left_operand, struct timespec right_operand);
bool            timespec_expired(const struct timespec expiry_time);

/* ./stats.c */

double          calc_cumulative_rtt_avg(const double prev_avg_rtt, const double new_rtt, const size_t count);
double          calc_cumulative_rtt_smean(const double prev_smean, const double new_rtt, const size_t count);
double          calc_rtt_stddev(const double smean, const double mean, const size_t count);

/* ./net.c */

void            resolve_ip(const int ai_family, const struct sockaddr_storage *addr, char *ip_str, const size_t ip_str_size);
void            resolve_fqdn(const struct sockaddr_storage *addr, const socklen_t addrlen, char *host_str, const size_t host_str_size);
void            netaddr_to_ip(const netaddr_t *netaddr, char *ip_str, const size_t ip_str_size);

/* ./checksum.c */

uint16_t        compute_checksum(const uint8_t *hex_char_buffer, size_t len);

#endif // PING_UTILS_H