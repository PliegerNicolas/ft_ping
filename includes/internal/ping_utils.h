/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_utils.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/10 02:39:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/28 17:56:55 by nplieger         ###   ########.fr       */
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

/* Libc */
# include <stdbool.h> // FOR: bool
# include <stddef.h> // FOR: NULL, size_t
# include <assert.h> // FOR: assert()
# include <limits.h> // FOR: INT_MAX, INT_MIN
# include <float.h> // FOR: DBL_MAX, DBL_MIN
# include <errno.h> // FOR: errno, EINVAL, EPERM, ...
# include <stdint.h> // FOR: uint8_t, ...
# include <string.h> // FOR: strlen(), strcmp(), strncmp(), strchr(), ...
# include <stdlib.h> // FOR: strtol()
# include <ctype.h> // FOR: isspace()
# include <time.h> // FOR: struct timespec, clock_gettime(), ...
# include <sys/socket.h> // For getnameinfo(), ...
# include <arpa/inet.h> // For inet_ntop(), ...
# include <netdb.h> // For NI_MAXHOST
# include <math.h> // For HUGE_VALF


/* Non libc */

/* Annexe headers. */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define MAX(a, b) ((a) > (b) ? (a) : (b))
# define MIN(a, b) ((a) < (b) ? (a) : (b))

# define CEIL(x) ((int)(x) + ((x) > (int)(x)))
# define FLOOR(x) ((int)(x))

# ifndef NI_MAXHOST
#  define NI_MAXHOST 1025
# endif

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

typedef enum exit_codes_e {
    EC_SUCCESS  = 0,
    EC_NO_REPLY = 1,
    EC_ERROR    = 2,
    EC_USAGE    = 64, // cf. <sysexits.h>
} exit_codes_t;

/* * =============================== STRUCTS =============================== * */

typedef struct socket_s {
    int fd;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
} sock_t;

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

/* ./int.c */

const char      *parse_int(const char *s, int *out);

/* ./double.c */

const char      *parse_double(const char *s, double *out);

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

#endif // PING_UTILS_H