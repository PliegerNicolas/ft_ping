/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_config.h                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 18:38:43 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/20 22:29:20 by nplieger         ###   ########.fr       */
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
    union {
        uint16_t runtime_flags; // Access all bitmask flags at once.
        struct { // Or access them per value.
            uint16_t    rtf_ipv4:1;
            uint16_t    rtf_ipv6:1;
            uint16_t    rtf_verbose:1;
            uint16_t    rtf_flood:1;
            uint16_t    rtf_numeric:1;
            uint16_t    rtf_ignore_routing:1;
        };
    };
} config_t;

typedef struct ping_context_s {
    struct sockaddr_storage dest;
    struct probes {
        unsigned    sent;
        unsigned    received;
        unsigned    errored;
        unsigned    timedout;
    } probes;
} pingctx_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

// default.c

void    init_config(config_t *restrict config);

#endif // PING_CONFIG_H