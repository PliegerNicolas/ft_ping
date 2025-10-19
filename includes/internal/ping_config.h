/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_config.h                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:38:43 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 19:44:39 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_CONFIG_H
# define PING_CONFIG_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <stdint.h> // FOR: uint8_t, uint32_t...
# include <stddef.h> // FOR: NULL...

/* Non libc */

/* Annexe headers */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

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

    int                 preload;
    int                 timeout_secs;
    int                 linger_secs;
    int                 bytes_to_send;
    const char          *hex_pattern;
    uint8_t             hop_limit; // ttl
    uint8_t             type_of_system; // tos
    ip_timestamp_flag_t ip_timestamp_flag;

    prog_cntlr_flag_t   pcntlr_flag;
    uint32_t            runtime_flags;
} config_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

// default.c

void    init_config(config_t *restrict config);

#endif // PING_CONFIG_H