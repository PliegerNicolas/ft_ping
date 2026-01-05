/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_error.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 19:19:29 by nplieger          #+#    #+#             */
/*   Updated: 2026/01/14 00:00:06 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_ERROR_H
# define PING_ERROR_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <stdarg.h> // FOR: va_list, va_start(), va_end(), ...
# include <stdio.h> // FOR: printf(), fprintf(), ...
# include <string.h> // FOR: strerror(), ...
# include <stdlib.h> // FOR: exit(), ...

/* Non libc */

/* Annexe headers */
# include "ping_options.h"
# include "ping_utils.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define EXECBASENAME_ALIAS ("ft_ping")

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct parsed_option_s parsed_opt_t; // options.h
typedef struct matched_option_s matched_opt_t; // options.h

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./base.c */

void    ping_error(int status, int errnum, const char *format, ...);
void    ping_error_and_usage(int status, int errnum, const char *format, ...);

/* ./options.c */

void    ping_error_options_unrecognized_argument(int status, const parsed_opt_t parsed_opt);
void    ping_error_options_argument_required(int status, const matched_opt_t matched_opt);
void    ping_error_options_ambiguous_arguments(int status, const char *option_name, const char *ambiguous_names[]);

/* ./ping.c */

#endif // PING_ERROR_H