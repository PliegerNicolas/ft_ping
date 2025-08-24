/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ping.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025/08/24 23:49:08 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef FT_PING_H
# define FT_PING_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */

/* Types: bool, size_t */
# include <stdbool.h>
# include <stddef.h>

/* Libc */
# include <stdio.h>
# include <string.h>

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

# define MAX(a, b) ((a) > (b) ? (a) : (b))
# define MIN(a, b) ((a) < (b) ? (a) : (b))

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

typedef struct {
    const char  short_opt;
    const char  *long_opt;
    const char  *arg;
    const char *desc;
} option_t;

// // typedef enum {
// //     OPTION_SHORT, // For args such as: -h
// //     OPTION_LONG, // For args such as: --help
// // } option_type_t;

// // typedef enum {
// //     ARG_NONE,
// //     ARG_OPTIONAL,
// //     ARG_MANDATORY,
// // } arg_expectancy_t;

// // typedef struct {
// //     const char          *name; // ex: "help" or "h"
// //     const option_type_t type;
// // } option_key_t;

// // typedef struct {
// //     const option_key_t     *keys;
// //     const arg_expectancy_t  arg_expectancy;
// //     const char              *desc;
// // } option_t;

// typedef struct {
//     bool    is_root;
//     int     flags;
// } options_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* Global var */

/* Functions */

const option_t  *get_options();
void            put_help();

#endif // FT_PING_H