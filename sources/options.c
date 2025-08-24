/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 23:12:16 by nplieger          #+#    #+#             */
/*   Updated: 2025/08/25 00:24:13 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

const option_t  *get_options()
{
    static const option_t help_options[] = {
        { '?', "help", 0, "give this help list" },
        { 'V', "version", 0, "print program version" },
        { 0, "usage", 0, "give a short usage message" },
        { 'v', "verbose", 0, "verbose output" },
        { 'f', "flood", 0, "flood ping (root only)" },
        { 'l', "preload", "NUMBER", "send NUMBER packets as fast as possible before falling into normal mode of behavior (root only)" },
        { 'n', "numeric", 0, "do not resolve host addresses" },
        { 'w', "timeout", "N", "stop after N seconds" },
        { 'W', "linger", "N", "number of seconds to wait for a response" },
        { 'p', "pattern", "PATTERN", "fill ICMP packet with given pattern (hex)" },
        { 'r', "ignore-routing", 0, "send directly to a host on an attached network" },
        { 's', "tos", "N", "set type of service (TOS) to NUM" },
        { 0, "ttl", "N", "specify N as time-to-live" },
        { 0, "ip-timestamp", "FLAG", "IP timestamp of type FLAG, which is one of \"tsonly\" and \"tsaddr\"" },
        { 0, 0, 0, 0 },
    };

    return help_options;
}