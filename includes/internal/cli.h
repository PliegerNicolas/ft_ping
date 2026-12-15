/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cli.h                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 00:43:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CLI_H
# define CLI_H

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
# include "config.h"

/* Library headers */
# include <assert.h>
# include <stdbool.h>
# include <stddef.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

# define OPTIONS_MAX_LONG_NAMES (5)
# define OPTIONS_MAX_SHORT_NAMES (5)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/**
 * @brief Negative results of the word handlers. A positive result is the
 *        number of words consumed.
*/
enum cli_parse_e {
    CLI_PARSE_INVALID_VALUE = -3,   // A setter rejected the value. It printed the error itself.
    CLI_PARSE_NOT_FOUND     = -2,   // No option matches the word. Nothing printed yet.
    CLI_PARSE_ERROR         = -1,   // Usage error. Already printed.
};

enum opt_arg_e {
    OPT_ARG_NONE,
    OPT_ARG_REQUIRED,
};

/* * ========================== STRUCTS & UNIONS =========================== * */

struct option_s {
    const char      *long_names[OPTIONS_MAX_LONG_NAMES];
    const char      short_names[OPTIONS_MAX_SHORT_NAMES];
    enum opt_arg_e  arg;
    const char      *arg_hint;
    const char      *summary;
    set_cfg_fn      *set;
};

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* cli/parse.c */

int                     cli_parse_args(struct config_s *cfg, int argc, char *argv[]);

/* cli/long_word.c */

int                     handle_long_word(struct config_s *cfg, const char *word, const char *next_word);

/* cli/short_word.c */

int                     handle_short_word(struct config_s *cfg, const char *word, const char *next_word);

/* cli/errors.c */

int                     cli_error_unrecognized(const char *word);
int                     cli_error_invalid_short(char short_name);
int                     cli_error_short_requires_arg(char short_name);
int                     cli_error_long_requires_arg(const char *long_name);
int                     cli_error_long_no_arg(const char *long_name);
int                     cli_error_ambiguous(const char *word);
void                    cli_error_try_help(void);

/* cli/options.c */

const struct option_s   *get_options(void);
size_t                  get_options_length(void);

#endif /* CLI_H */
