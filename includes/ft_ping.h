/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ping.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 03:18:19 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef FT_PING_H
# define FT_PING_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */
# include "options.h"
# include "utils.h"
# include "print.h"

/* types */
# include <stddef.h> // NULL
# include <stdint.h> // uint32_t
# include <stdbool.h> // bool

/* macros */

/* Libc */
# include <assert.h> // assert

/* printf family */
# include <stdio.h>


/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define MAX(a, b) ((a) > (b) ? (a) : (b))
# define MIN(a, b) ((a) < (b) ? (a) : (b))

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
} runtime_flag_t;

/** @note Intended to be used with `config_t.ip_timestamp_flag`. */
typedef enum ip_timestamp_flag_e {
    IP_TIMESTAMP_TSADDR     = 0,
    IP_TIMESTAMP_TSONLY     = 1,
} ip_timestamp_flag_t;

/* * =============================== STRUCTS =============================== * */

/**
 * @brief Holds the runtiem configuration of the program.
*/
typedef struct config_s {
    const char          *host_operand;
    const bool          is_root;

    int                 preload;
    int                 timeout_secs;
    int                 linger_secs;
    const char          *hex_pattern;
    int                 max_router_hops;
    int                 type_of_system; // TODO ?
    ip_timestamp_flag_t ip_timestamp_flag;

    prog_cntlr_flag_t   pcntlr_flag;
    uint32_t            runtime_flags;
} config_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* Global var */

/* Functions */

config_t    set_default_config();

#endif // FT_PING_H