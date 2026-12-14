/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 19:19:29 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/30 00:04:14 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef ERROR_H
# define ERROR_H

/* *************************************************************************** */
/* *                           FORWARD DECLARATIONS                          * */
/* *************************************************************************** */

typedef struct parsed_option_s parsed_opt_t;    // options.h
typedef struct matched_option_s matched_opt_t;  // options.h

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Project headers */
# include "feature_macros.h"

/* Library headers */
# include <stdarg.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

# define EXECBASENAME_ALIAS ("ft_ping")

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/* * ========================== STRUCTS & UNIONS =========================== * */

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* error/base.c */

void    ping_error(int status, int errnum, const char *format, ...);
void    ping_error_and_usage(int status, int errnum, const char *format, ...);

/* error/options.c */

void    ping_error_options_unrecognized_argument(int status, const parsed_opt_t parsed_opt);
void    ping_error_options_argument_required(int status, const matched_opt_t matched_opt);
void    ping_error_options_ambiguous_arguments(int status, const char *option_name, const char *ambiguous_names[]);

#endif /* ERROR_H */
