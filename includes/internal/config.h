/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   config.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 17:02:07 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONFIG_H
# define CONFIG_H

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
# include <unistd.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

/* Default config values */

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
# define ICMP_FLOOD_INTERVAL_S (0.010)

/* Min config values */

# define ICMP_MIN_LINGER_S (1)
# define ICMP_MIN_USER_INTERVAL_S (0.2) // Applies when not run by root.
# define ICMP_MAX_USER_PRELOAD (3) // Applies when not run by root.

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/**
 * @brief Specifies the different launch modes controlling the application's main behaviour.
 * @note Intended to be used with `config_s.pcntlr_flag`.
*/
typedef enum prog_cntlr_flag_e {
    PROG_CNTLR_DEFAULT  = 0,
    PROG_CNTLR_HELP     = 1,
    PROG_CNTLR_VERSION  = 2,
    PROG_CNTLR_USAGE    = 3,
} prog_cntlr_flag_t;

/** @note Intended to be used with `config_s.ip_timestamp_flag`. */
typedef enum ip_timestamp_flag_e {
    IP_TIMESTAMP_TSADDR = 0,
    IP_TIMESTAMP_TSONLY = 1,
} ip_timestamp_flag_t;

/* * ========================== STRUCTS & UNIONS =========================== * */

/**
 * @brief Holds the configuration of the program, as given by the user.
*/
struct config_s {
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
            uint16_t    rtf_interval:1;         // An interval was given. Incompatible with flood mode.
        };
    };
};

/* * =============================== TYPEDEFS ============================== * */

/**
 * @brief Sets an option from its value (`NULL` for options without argument).
 * @return 0 on success. -1 on an invalid value, after printing the error.
*/
typedef int set_cfg_fn(struct config_s *cfg, const char *val);

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* config/defaults.c */

void        config_set_defaults(struct config_s *restrict cfg);

/* config/set.c */

set_cfg_fn  set_cfg_host;
set_cfg_fn  set_cfg_help;
set_cfg_fn  set_cfg_version;
set_cfg_fn  set_cfg_usage;
set_cfg_fn  set_cfg_preload;
set_cfg_fn  set_cfg_count;
set_cfg_fn  set_cfg_timeout;
set_cfg_fn  set_cfg_linger;
set_cfg_fn  set_cfg_interval;
set_cfg_fn  set_cfg_size;
set_cfg_fn  set_cfg_pattern;
set_cfg_fn  set_cfg_time_to_live;
set_cfg_fn  set_cfg_type_of_service;
set_cfg_fn  set_cfg_ip_timestamp;
set_cfg_fn  set_cfg_verbose;
set_cfg_fn  set_cfg_ipv4;
set_cfg_fn  set_cfg_ipv6;
set_cfg_fn  set_cfg_flood;
set_cfg_fn  set_cfg_numeric;
set_cfg_fn  set_cfg_ignore_routing;
set_cfg_fn  set_cfg_debug;

#endif /* CONFIG_H */
