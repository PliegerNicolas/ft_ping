/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 17:02:07 by nplieger          #+#    #+#             */
/*   Updated: 2026/06/30 14:08:59 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef OPTIONS_H
# define OPTIONS_H

/* *************************************************************************** */
/* *                           FORWARD DECLARATIONS                          * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Project headers */
# include "feature_macros.h"
# include "common.h"
# include "error.h"

/* Library headers */
# include <stdint.h>
# include <stdbool.h>
# include <limits.h>
# include <float.h>

# include <assert.h>
# include <errno.h>

# include <string.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

# define OPTIONS_LENGTH (20)
# define OPTION_MAX_LONG_NAMES (5)

#define POSARG_TYPE_LIST \
    X(ARG_TYPE_NONE, "NONE") \
    X(ARG_TYPE_NBR, "NUM") \
    X(ARG_TYPE_STR, "STR") \
    X(ARG_TYPE_ENUM, "ENUM")

/* Default option values */

# define ICMP_DEFAULT_MAX_PROBES (ICMP_INFINITE_MAX_PROBES)
# define ICMP_DEFAULT_TIMEOUT_S (ICMP_NO_TIMEOUT)
# define ICMP_DEFAULT_LINGER_S (10)
# define ICMP_DEFAULT_PRELOAD (0)
# define ICMP_DEFAULT_INTERVAL_S (1.0f)
# define ICMP_DEFAULT_PAYLOAD_SIZE (64 - ICMP_MAX_HEADER_SIZE)
# define ICMP_DEFAULT_HEX_PATTERN (NULL)
# define ICMP_DEFAULT_TTL (0) // 0 means the kernel default TTL.
# define ICMP_DEFAULT_TOS (0) // 0 means the kernel default TOS/DSCP.
# define ICMP_DEFAULT_IP_TIMESTAMP_FLAG (IP_TIMESTAMP_TSADDR)

/* Min option values */

# define ICMP_MIN_MAX_PROBES (0)
# define ICMP_MIN_TIMEOUT_S (1)
# define ICMP_MIN_LINGER_S (1)
# define ICMP_MIN_PRELOAD (0)
# define ICMP_MIN_INTERVAL_S (0.010f)

/* Max option values */

# define ICMP_MAX_MAX_PROBES (UINT_MAX)
# define ICMP_MAX_TIMEOUT_S (INT_MAX)
# define ICMP_MAX_LINGER_S (10)
# define ICMP_MAX_PRELOAD (UINT_MAX)
# define ICMP_MAX_INTERVAL_S (DBL_MAX)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/**
 * @brief Specifies the different launch modes controlling the application's main behaviour.
 * @note Intended to be used with `options_t.pcntlr_flag`.
*/
typedef enum prog_cntlr_flag_e {
    PROG_CNTLR_DEFAULT  = 0,
    PROG_CNTLR_HELP     = 1,
    PROG_CNTLR_VERSION  = 2,
    PROG_CNTLR_USAGE    = 3,
} prog_cntlr_flag_t;

/** @note Intended to be used with `options_t.ip_timestamp_flag`. */
typedef enum ip_timestamp_flag_e {
    IP_TIMESTAMP_TSADDR = 0,
    IP_TIMESTAMP_TSONLY = 1,
} ip_timestamp_flag_t;

typedef enum positional_argument_requirement_e {
    ARG_NONE        = 0,
    ARG_OPTIONAL    = 1,
    ARG_REQUIRED    = 2,
} posarg_req_t;

typedef enum positional_argument_type_e {
    #define X(name, str) name,
    POSARG_TYPE_LIST
    #undef X
} posarg_type_t;

typedef enum option_type_e {
    OPT_SHORT,
    OPT_LONG,
    OPT_END_OF_OPTIONS,
    OPT_UNKNOWN,
} option_type_t;

/* * ========================== STRUCTS & UNIONS =========================== * */

/* Options */

/**
 * @brief Holds the runtime options of the program.
*/
typedef struct options_s {
    prog_cntlr_flag_t   pcntlr_flag;            // How the program should globally behave for it's lifetime.
    const char          *host_operand;          // The target host to ping (hostname or IP address).
    unsigned int        count;                  // Number of ICMP packets to send for the program's lifetime.
    int                 timeout_s;              // Time the program should run since start, in seconds.
    int                 linger_s;               // Maximum time to wait for a ICMP packet reply, in seconds.
    double              interval_s;             // Minimum time to wait between sending each ICMP packet, in seconds.
    unsigned int        preload;                // Flood <preload> packets. Then send the rest normally.
    unsigned int        size;                   // Size in bytes of the ICMP packet's payload.
    const char          *hex_pattern;           // Pattern with which to fill the remaining bytes of the ICMP packet's payload
    unsigned int        time_to_live;           // Number of hops (TTL) an ICMP packet can traverse before expiring. It prevents looping forever in case of routing errors.
    unsigned int        type_of_service;        // A bitmask suggesting the packet's network priority (TOS/DSCP). Interpretation is router-dependent.
    ip_timestamp_flag_t ip_timestamp_flag;      // How the timestamp should be recorded in the IP header.

    union {
        uint16_t runtime_flags;                 // Access all bitmask flags at once.
        struct {                                // Or access them per value.
            uint16_t    rtf_ipv4:1;             // Use IPv4 protocol only.
            uint16_t    rtf_ipv6:1;             // Use IPv6 protocol only.
            uint16_t    rtf_verbose:1;          // Enable verbose output.
            uint16_t    rtf_flood:1;            // Enable flood mode (send packets as fast as possible. Display is adapted accordingly)
            uint16_t    rtf_numeric:1;          // Do not resolve hostname. Host operand is treated as a numeric.
            uint16_t    rtf_ignore_routing:1;   // Bypass the routing table, sending packets directly to hosts on local network interfaces.
            uint16_t    rtf_debug:1;            // Set the SO_DEBUG socket option.
        };
    };
} options_t;

/* Options parsing */

/**
 * @param name The argument after removing leading dashes.
 * @param type Type of option.
 * @note With `type == OPT_SHORT`, `name` can contain a group of short option names.
*/
typedef struct parsed_option_s {
    char            *extended_name;
    option_type_t   type;
} parsed_opt_t;

/**
 * @param name Matching `option_spec_t`.name
 * @param type Matching `option_spec_t`.posarg_req
 * @note With `type == OPT_SHORT`, `name`'s first character should be the matched short option name. 
*/
typedef struct matched_option_s {
    const char          *name;
    const option_type_t type;
} matched_opt_t;

/* Positional argument */

typedef struct positional_argument_s {
    const char          *arg;
    posarg_req_t  requirement;
} posarg_t;

/* Option specs */

typedef bool    (*set_option_fn)(options_t *config, const matched_opt_t matched_opt, const posarg_t posarg);

typedef struct option_spec_s {
    const char          *long_names[OPTION_MAX_LONG_NAMES];
    const char          *short_names;
    const posarg_req_t  posarg_req;
    const posarg_type_t posarg_type;
    const char          *description;
    const set_option_fn set_option;
} option_spec_t;

typedef struct picked_option_spec_s {
    const option_spec_t *option_spec;
    const char          *matched_option_name;
    posarg_t            extracted_posarg;
    option_type_t       type;
} picked_option_spec_t;

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* options/default.c */

void                    set_default_options(options_t *restrict options);

/* options/options.c */

options_t               parse_options(int argc, char *argv[]);

/* options/specs.c */

const option_spec_t     *get_options(void);

/* options/deserialize/parse_arg.c */

parsed_opt_t            parse_arg(char *arg);

/* options/deserialize/posarg.c */

bool                    is_argument_expected(const posarg_req_t posarg_requirement);
bool                    is_posarg_requirement_satisfied(const posarg_t posarg);

/* options/deserialize/pick_option.c */

picked_option_spec_t    pick_short_option_spec(const option_spec_t option_specs[], const char *extended_short_opt_name);
picked_option_spec_t    pick_long_option_spec(const option_spec_t option_specs[], char *extended_long_opt_name);

/* options/deserialize/set_option.c */

bool                    set_options(const option_spec_t option_specs[], options_t *config, const parsed_opt_t parsed_option, const char *next_arg);

#endif /* OPTIONS_H */
