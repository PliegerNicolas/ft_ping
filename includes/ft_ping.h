/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ping.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/13 02:51:40 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef FT_PING_H
# define FT_PING_H

# ifndef DEBUG
#  define DEBUG 0
# endif

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Libc */
# include <stdint.h> // FOR: uint8_t, uint32_t ...
# include <unistd.h> // FOR: geteuid()
# include <stdlib.h> // FOR: EXIT_SUCCESS, EXIT_FAILURE
# include <assert.h> // FOR: assert()

# include <sys/types.h> // FOR: 
# include <sys/socket.h> // FOR: AF_INET, SOCK_RAW...
# include <netdb.h> // FOR: struct addrinfo, getaddrinfo...

/* Non libc */

/* Annexe headers */
# include "utils.h"
# include "print.h"
# include "options.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/**
 * @brief Specifies the different launch modes controlling the application's main behaviour.
 * @note Intended to be used with `config_t.pcntlr_flag`.
*/
typedef enum prog_cntlr_flag_e {
    PROG_CNTLR_DEFAULT  = 0,
    PROG_CNTLR_HELP     = 1,
    PROG_CNTLR_VERSION  = 2,
    PROG_CNTLR_USAGE    = 3,
} prog_cntlr_flag_t;

/** @note Intended to be used with `config_t.runtime_flags` bitmask. */
typedef enum runtime_flag_e {
    RUNTIME_FLAG_VERBOSE        = 1U << 0,  /**< Verbose output enabled */
    RUNTIME_FLAG_FLOOD          = 1U << 1,  /**< Flood mode enabled */
    RUNTIME_FLAG_NUMERIC        = 1U << 2,  /**< Numeric output (no DNS resolution) */
    RUNTIME_FLAG_IGNORE_ROUTING = 1U << 3,  /**< Ignore routing table */
    RUNTIME_FLAG_IPV4           = 1U << 4,  /**< Resolve IPv4 */
    RUNTIME_FLAG_IPV6           = 1U << 5,  /**< Resolve IPv6 */
} runtime_flag_t;

/** @note Intended to be used with `config_t.ip_timestamp_flag`. */
typedef enum ip_timestamp_flag_e {
    IP_TIMESTAMP_TSADDR     = 0,
    IP_TIMESTAMP_TSONLY     = 1,
} ip_timestamp_flag_t;

/* * =============================== STRUCTS =============================== * */

/**
 * @brief Holds the runtime configuration of the program.
*/
typedef struct config_s {
    const char          *host_operand;
    bool                is_root;

    int                 preload;
    int                 timeout_secs;
    int                 linger_secs;
    const char          *hex_pattern;
    uint8_t             max_router_hops;
    uint8_t             type_of_system;
    ip_timestamp_flag_t ip_timestamp_flag;

    prog_cntlr_flag_t   pcntlr_flag;
    uint32_t            runtime_flags;
} config_t;

// /**
//  * @brief Holds information about the network target of our ping command.
// */
// typedef struct target_s {
//     int                     fd;
//     sa_family_t             addr_family;
//     socklen_t               addr_len;
//     struct sockaddr_storage addr;
// } target_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

void        init_config(config_t *config);
int         ping(const config_t *config);
int         create_icmp_socket(const struct addrinfo *ai);

// runtime_flags

int         configure_ai_family(const uint32_t runtime_flags);
int         configure_ai_flags(const uint32_t runtime_flags);

#endif // FT_PING_H