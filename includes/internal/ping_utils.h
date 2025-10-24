/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_utils.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/10 02:39:46 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/24 01:17:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_UTILS_H
# define PING_UTILS_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Libc */
# include <stdbool.h> // FOR: bool
# include <stddef.h> // FOR: NULL, size_t
# include <assert.h> // FOR: assert()
# include <limits.h> // FOR: INT_MAX, INT_MIN
# include <errno.h> // FOR: errno, EINVAL, EPERM, ...
# include <stdint.h> // FOR: uint8_t, ...
# include <string.h> // FOR: strlen(), strcmp(), strncmp(), strchr(), ...
# include <stdlib.h> // FOR: strtol()
# include <ctype.h> // FOR: isspace()

/* Non libc */

/* Annexe headers. */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define MAX(a, b) ((a) > (b) ? (a) : (b))
# define MIN(a, b) ((a) < (b) ? (a) : (b))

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

/* string.c */

bool        is_empty_str(const char *str);
size_t      count_leading_chars(const char *arg, const char c, const size_t max);
char        *split_str_by_char(char *str, const char c);
const char  *strnbrk(const char *s, const char *chars, size_t len);
const char  *strrnws(const char *s, size_t len);
const char  *strrnnws(const char *s, size_t len);

/* int.c */

const char  *parse_int(const char *s, int *out);

/* char.c */

bool        is_digit_char(const int c);
bool        is_alpha_char(const int c);
bool        is_hex_char(const int c);
int         to_lower(const int c);
uint8_t     hex_char_to_byte(const int c);

/* hex.c */

const char  *strchr_non_hex(const char *s);
void        hexstr_to_bytes(const char *hexstr, uint8_t *bytes_buffer, size_t max_bytes);

#endif // PING_UTILS_H