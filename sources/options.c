/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/20 22:40:06 by nplieger          #+#    #+#             */
/*   Updated: 2025/08/21 00:24:39 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

#include <stdio.h>

static const option_t options[] = {
    {
        (const option_key_t[]) {
            { "help", OPTION_LONG },
            // { "h", OPTION_SHORT },
            { "?", OPTION_SHORT },
        },
        ARG_NONE,
        "Give this help list and exit.",
    },
    {
        (const option_key_t[]) {
            { "verbose", OPTION_LONG },
            { "v", OPTION_SHORT },
        },
        ARG_NONE,
        "Verbose output.",
    },
    {
        (const option_key_t[]) {
            { "flood", OPTION_LONG },
            { "f", OPTION_SHORT },
        },
        ARG_NONE,
        "Flood ping (root only).",
    },
    {
        (const option_key_t[]) {
            { "preload", OPTION_LONG },
            { "l", OPTION_SHORT },
        },
        ARG_MANDATORY,
        "Flood ping (root only).",
    },
    {
        (const option_key_t[]) {
            { "numeric", OPTION_LONG },
            { "n", OPTION_SHORT },
        },
        ARG_NONE,
        "Do not resolve host addresses.",
    },
    {
        (const option_key_t[]) {
            { "timeout", OPTION_LONG },
            { "w", OPTION_SHORT },
        },
        ARG_MANDATORY,
        "Stop after N seconds.",
    },
    {
        (const option_key_t[]) {
            { "linger", OPTION_LONG },
            { "W", OPTION_SHORT },
        },
        ARG_MANDATORY,
        "Max number of seconds to wait for response.",
    },
    {
        (const option_key_t[]) {
            { "pattern", OPTION_LONG },
            { "p", OPTION_SHORT },
        },
        ARG_MANDATORY,
        "Fill ICMP packet with given pattern (hex).",
    },
    {
        (const option_key_t[]) {
            { "ignore-routing", OPTION_LONG },
            { "r", OPTION_SHORT },
        },
        ARG_NONE,
        "Send directly to a host on an attached network.",
    },
    {
        (const option_key_t[]) {
            { "size", OPTION_LONG },
            { "s", OPTION_SHORT },
        },
        ARG_MANDATORY,
        "Send NUMBER data octets.",
    },
    {
        (const option_key_t[]) {
            { "tos", OPTION_LONG },
            { "T", OPTION_SHORT },
        },
        ARG_MANDATORY,
        "Set type of service (TOS) to NUM.",
    },
    {
        (const option_key_t[]) {
            { "ttl", OPTION_LONG },
        },
        ARG_MANDATORY,
        "Specify N as time-to-live.",
    },
    {
        (const option_key_t[]) {
            { "ip-timestamp", OPTION_LONG },
        },
        ARG_MANDATORY,
        "IP timestamp of type FLAG, which is one of \"tsonly\" and \"tsaddr\".",
    },
    { 0, 0, 0 },
};

void    parse_args(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++)
    {
        printf("[%d] %s\n", i, argv[i]);
    }
}
