/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   feature_macros.h                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 12:00:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 12:00:00 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FEATURE_MACROS_H
# define FEATURE_MACROS_H

/**
 * This header must be the first element included anywhere.
 * It ensures that all the required features are enabled.
*/

/* *************************************************************************** */
/* *                          FEATURE TEST MACROS                            * */
/* *************************************************************************** */

/** @brief POSIX (struct timespec, getaddrinfo, etc.). */
# ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L
# endif

/** @brief BSD/Linux (ICMP headers, etc.). */
# ifndef _DEFAULT_SOURCE
#  define _DEFAULT_SOURCE
# endif

/* *************************************************************************** */
/* *                              BUILD MODE                                 * */
/* *************************************************************************** */

/** @brief Debug mode: 0 or 1, set by the Makefile (`make DEBUG=1`). */
# ifndef DEBUG
#  define DEBUG 0
# endif

/** @brief Keeps <assert.h>'s `NDEBUG` flag in sync with DEBUG. */
# if !DEBUG && !defined(NDEBUG)
#  define NDEBUG
# endif

#endif /* FEATURE_MACROS_H */
