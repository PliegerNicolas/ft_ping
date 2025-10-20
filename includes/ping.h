/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/20 22:09:59 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// REF: https://ftpmirror.gnu.org/inetutils/inetutils-2.0.tar.gz

#ifndef PING_H
# define PING_H

# ifndef DEBUG
#  define DEBUG 0
# endif

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Libc */
# include <unistd.h> // FOR: setuid(), getuid(), ...
# include <poll.h> // FOR: poll()...
# include <signal.h> // signal()...


/* Non libc */

/* Annexe headers */
# include "ping_config.h"
# include "ping_options.h"
# include "ping_icmp.h"
# include "ping_utils.h"
# include "ping_error.h"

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

/* Global variables */

extern volatile sig_atomic_t    running;

/* Functions */

// ping.c

exit_codes_t    ping(const config_t *config);
exit_codes_t    ping_run(const config_t *config, int *last_errno, const sock_t sock);

// privileges.c

void            drop_privileges();

#endif // PING_H