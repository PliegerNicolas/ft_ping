/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:48:12 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 03:34:50 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PRINT_H
# define PRINT_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */

/* Libc */

/* printf family */
# include <stdio.h>


/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* Global var */

/* Functions */

void    print_config(const config_t *config);
void    print_launch_tips();
void    print_argument_required(const matched_opt_t matched_option);

void    print_invalid_value(const char *subject, const char *value, const char *err_substr);
void    print_unsupported_type(const char *subject, const char *value);
void    print_unrecognized_argument(const parsed_opt_t parsed_opt);
void    print_ambiguous_option_names(const char *ambiguous_names[], const char *option_name);

// void    print_invalid_short_option_spec(const char short_option_name);
// void    print_unrecognized_long_option_spec(const char *long_option_name);
// void    print_missing_argument(const matched_option_t option);

#endif // PRINT_H