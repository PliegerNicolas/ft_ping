/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ping.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025/08/21 00:20:39 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FT_PING_H
# define FT_PING_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */

/* For bool */
# include <stdbool.h>

/* For size_t */
#include <stddef.h>

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

typedef enum {
    OPTION_SHORT, // For args such as: -h
    OPTION_LONG, // For args such as: --help
} option_type_t;

typedef enum {
    ARG_NONE,
    ARG_OPTIONAL,
    ARG_MANDATORY,
} arg_expectancy_t;

typedef struct {
    const char          *name; // ex: "help" or "h"
    const option_type_t type;
} option_key_t;

typedef struct {
    const option_key_t     *keys;
    const arg_expectancy_t  arg_expectancy;
    const char              *desc;
} option_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* Global var */

/* Functions */

void    parse_args(int argc, char *argv[]);

#endif // FT_PING_H