/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/12 17:26:24 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/14 03:03:16 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PRINT_H
# define PRINT_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Libc */
# include <stddef.h> // FOR: size_t
# include <stdio.h> // FOR: printf family functions
# include <assert.h> // FOR: assert()

/* Non libc */

/* Annexe headers. */
# include "options.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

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

/* common.c */

void    print_launch_tips(FILE *out);

/* cli.c */

void    print_argument_required(FILE *out, const matched_opt_t matched_option);
void    print_unrecognized_argument(FILE *out, const parsed_opt_t parsed_opt);
void    print_invalid_value(FILE *out, const char *subject, const char *value, const char *err_substr);
void    print_unsupported_type(FILE *out, const char *subject, const char *value);
void    print_ambiguous_option_names(FILE *out, const char *ambiguous_names[], const char *option_name);

/* ping.c */

void    print_missing_host_operand(FILE *out);
void    print_invalid_icmp_target(FILE *out, const int target_errcode);

#endif // PRINT_H