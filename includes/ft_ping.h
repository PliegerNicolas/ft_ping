/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ping.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          #+#  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025-06-01 10:33:21 by nplieger          #+#    #+#             */
/*   Updated: 2025-06-01 10:33:21 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FT_PING_H
# define FT_PING_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers. */

/* Types */
# include <stdbool.h>

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

// -h, --help, -?: display help menu and exit.

// -f: flood ping, setting interval to 0 if not specified explicitly.
// -i <interval = 1>: wait <interval> seconds between sending each packet. Disabled in flood mode.
// -l <preload = 1>: bursts preload number of requests immediatly without awaiting them.

// -s <packetsize = 56>: 

// -t <ttl = 64>: time to live. Number of hops that can be traversed assuming each hop reduces the TTL by 1.
// -T <timestamp_mode> <destination>: add/exclude a timestamp and/or client's address.

// -v: verbose
// -V: display version and exit.

// -w <deadline = 0>: total time to keep sending ping requests. 0 is infinite
// -W <timeout = 10>: time to wait for each request.

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* Global var */

/* Mandatory functions */

/* Internal functions */

# pragma GCC visibility push(hidden)
# pragma GCC visibility pop

#endif // FT_PING_H