/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 00:43:00 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/cli.h"

/* * =============================== STATIC =============================== * */

static const struct option_s    options[] = {
    // `config_s.pcntlr_flag`
    { .long_names = { "help" },     .short_names = "h?", .arg = OPT_ARG_NONE, .summary = "Give this help list",         .set = set_cfg_help },
    { .long_names = { "version" },  .short_names = "V",  .arg = OPT_ARG_NONE, .summary = "Print program version",       .set = set_cfg_version },
    { .long_names = { "usage" },                         .arg = OPT_ARG_NONE, .summary = "Give a short usage message",  .set = set_cfg_usage },
    // `config_s.preload` // ✅ (ensure root only though)
    {
        .long_names = { "preload" }, .short_names = "l", .arg = OPT_ARG_REQUIRED, .arg_hint = "NUMBER",
        .summary = "Send NUMBER packets as fast as possible before falling into normal mode of behavior (root only)",
        .set = set_cfg_preload,
    },
    // `config_s.count`
    {
        .long_names = { "count" }, .short_names = "c", .arg = OPT_ARG_REQUIRED, .arg_hint = "NUMBER",
        .summary = "Stop after sending NUMBER ICMP packets",
        .set = set_cfg_count,
    },
    // `config_s.timeout_s`
    {
        .long_names = { "timeout" }, .short_names = "w", .arg = OPT_ARG_REQUIRED, .arg_hint = "N",
        .summary = "Stop after N seconds",
        .set = set_cfg_timeout,
    },
    // `config_s.linger_s`
    {
        .long_names = { "linger" }, .short_names = "W", .arg = OPT_ARG_REQUIRED, .arg_hint = "N",
        .summary = "Number of seconds to wait for a response",
        .set = set_cfg_linger,
    },
    // `config_s.interval_s`
    {
        .long_names = { "interval" }, .short_names = "i", .arg = OPT_ARG_REQUIRED, .arg_hint = "NUMBER",
        .summary = "wait NUMBER seconds between sending each packet",
        .set = set_cfg_interval,
    },
    // `config_s.size`
    {
        .long_names = { "size" }, .short_names = "s", .arg = OPT_ARG_REQUIRED, .arg_hint = "NUMBER",
        .summary = "Send NUMBER data octets",
        .set = set_cfg_size,
    },
    // `config_s.hex_pattern`
    {
        .long_names = { "pattern" }, .short_names = "p", .arg = OPT_ARG_REQUIRED, .arg_hint = "PATTERN",
        .summary = "Fill ICMP packet with given pattern (hex)",
        .set = set_cfg_pattern,
    },
    // `config_s.time_to_live` // ✅ // DOESN'T SHOW ERROR ATTENTION
    {
        .long_names = { "ttl", "time-to-live" }, .arg = OPT_ARG_REQUIRED, .arg_hint = "N",
        .summary = "Specify N as time-to-live",
        .set = set_cfg_time_to_live,
    },
    // `config_s.type_of_service`
    {
        .long_names = { "tos" }, .short_names = "T", .arg = OPT_ARG_REQUIRED, .arg_hint = "NUM",
        .summary = "Set type of service (TOS) to NUM",
        .set = set_cfg_type_of_service,
    },
    // `config_s.ip_timestamp_flag` // ❌
    {
        .long_names = { "ip-timestamp" }, .arg = OPT_ARG_REQUIRED, .arg_hint = "FLAG",
        .summary = "IP timestamp of type FLAG, which is one of \"tsonly\" or \"tsaddr\"",
        .set = set_cfg_ip_timestamp,
    },
    // `config_s.runtime_flags` (verbose: ❓ Depends on error management.)
    { .long_names = { "verbose" },          .short_names = "v", .arg = OPT_ARG_NONE, .summary = "Verbose output",                                 .set = set_cfg_verbose },
    { .long_names = { "ipv4" },             .short_names = "4", .arg = OPT_ARG_NONE, .summary = "Use IPv4",                                       .set = set_cfg_ipv4 },
    { .long_names = { "ipv6" },             .short_names = "6", .arg = OPT_ARG_NONE, .summary = "Use IPv6",                                       .set = set_cfg_ipv6 },
    { .long_names = { "flood" },            .short_names = "f", .arg = OPT_ARG_NONE, .summary = "Flood ping (root only)",                         .set = set_cfg_flood },
    { .long_names = { "numeric" },          .short_names = "n", .arg = OPT_ARG_NONE, .summary = "Do not resolve host addresses",                  .set = set_cfg_numeric },
    { .long_names = { "ignore-routing" },   .short_names = "r", .arg = OPT_ARG_NONE, .summary = "Send directly to a host on an attached network", .set = set_cfg_ignore_routing },
    { .long_names = { "debug" },            .short_names = "d", .arg = OPT_ARG_NONE, .summary = "Set the SO_DEBUG option",                        .set = set_cfg_debug },
};

/* * ============================== EXTERNAL ============================== * */

const struct option_s   *get_options(void) {
    return options;
}

size_t  get_options_length(void) {
    return sizeof(options) / sizeof(*options);
}
