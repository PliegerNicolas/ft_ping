/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 17:02:07 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 02:47:20 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef OPTIONS_H
# define OPTIONS_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */
// # include "utils.h"
// # include "print.h"

/* types */
# include <stdbool.h> // bool
# include <stddef.h> // NULL

/* libc */
# include <string.h> // strchr, strncmp, strlen
# include <stdlib.h> // exit

/* BSD macros */
# include <sysexits.h> // EX_USAGE

/* printf family */
# include <stdio.h>

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define OPTIONS_LENGTH (14)
# define OPTION_MAX_LONG_NAMES (5)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct config_s config_t;
// typedef struct matched_option_s matched_option_t;
// typedef struct positional_arg_s positional_arg_t;

/* * ================================ ENUMS ================================ * */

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

/* Global var */

/* Functions */

const option_spec_t     *get_options();
config_t                parse_args(int argc, char *argv[]);
parsed_opt_t            parse_option(char *arg);
bool                    is_argument_expected(const posarg_req_t posarg_requirement);
bool                    is_posarg_requirement_satisfied(const posarg_t posarg);

picked_option_spec_t    pick_short_option_spec(const option_spec_t option_specs[], const char *extended_short_opt_name);
picked_option_spec_t    pick_long_option_spec(const option_spec_t option_specs[], char *extended_long_opt_name);
bool                    set_options(const option_spec_t option_specs[], config_t *config, const parsed_opt_t parsed_option, const char *next_arg);
// const option_spec_t     *get_options();
// config_t                parse_args(int argc, char *argv[]);
// parsed_option_t         parse_option(char *arg);

// positional_arg_t        build_posarg(const char *arg, posarg_req_t requirement);
// bool                    is_posarg_requirement_fulfilled(positional_arg_t posarg);

// picked_option_spec_t    pick_short_option_spec(const option_spec_t option_specs[], const char *short_opt_name);
// picked_option_spec_t    pick_long_option_spec(const option_spec_t option_specs[], char *extended_long_opt_name);
// bool                    set_options(const option_spec_t option_specs[], config_t *config, const parsed_option_t option, const char *next_arg);

#endif // OPTIONS_H