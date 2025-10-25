/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_options.h                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 17:02:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 06:11:22 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_OPTIONS_H
# define PING_OPTIONS_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */

/* Non libc */

/* Annexe headers */
# include "ping_utils.h"
# include "ping_error.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define OPTIONS_LENGTH (19)
# define OPTION_MAX_LONG_NAMES (5)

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

typedef enum positional_argument_requirement_e {
    ARG_NONE        = 0,
    ARG_OPTIONAL    = 1,
    ARG_REQUIRED    = 2,
} posarg_req_t;

typedef enum option_type_e {
    OPT_SHORT,
    OPT_LONG,
    OPT_END_OF_OPTIONS,
    OPT_UNKNOWN,
} option_type_t;

/* * =============================== STRUCTS =============================== * */

/* Config */

/**
 * @brief Holds the runtime configuration of the program.
*/
typedef struct config_s {
    const char          *host_operand;

    int                 preload;
    int                 max_sent_probes;
    int                 timeout_secs;
    // int                 interval_secs;
    int                 linger_secs;
    int                 icmp_payload_size;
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
            uint16_t    rtf_debug:1;
        };
    };
} config_t;

/* Option */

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

typedef bool    (*set_option_fn)(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg);

typedef struct option_spec_s {
    const char          *long_names[OPTION_MAX_LONG_NAMES];
    const char          *short_names;
    const posarg_req_t  posarg_req;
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
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* config.c */

void                    init_default_config(config_t *restrict config);

/* args.c */

config_t                parse_args(int argc, char *argv[]);

/* option_specs.c */

const option_spec_t     *get_options();

/* option.c */

parsed_opt_t            parse_option(char *arg);

/* posarg.c */

bool                    is_argument_expected(const posarg_req_t posarg_requirement);
bool                    is_posarg_requirement_satisfied(const posarg_t posarg);

/* pick_option.c */

picked_option_spec_t    pick_short_option_spec(const option_spec_t option_specs[], const char *extended_short_opt_name);
picked_option_spec_t    pick_long_option_spec(const option_spec_t option_specs[], char *extended_long_opt_name);

/* set_option.c */

bool                    set_options(const option_spec_t option_specs[], config_t *config, const parsed_opt_t parsed_option, const char *next_arg);

#endif // PING_OPTIONS_H