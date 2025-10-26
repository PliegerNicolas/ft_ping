/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   specs.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 03:19:41 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/26 02:45:51 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_options.h"

/* * =============================== STATIC =============================== * */

static int  parse_int_or_exit(const char *s, const int min, const int max) {
    assert(s);
    int         parsed_int;
    const char  *invalid_substr = parse_int(s, &parsed_int);

    if (errno == EINVAL)
        ping_error(EC_USAGE, 0, "invalid value (`%s' near `%s')", s, invalid_substr);

    if ((errno == ERANGE && parsed_int == INT_MIN) || parsed_int < min)
        ping_error(EC_USAGE, 0, "option value too small: %s", s);

    if ((errno == ERANGE && parsed_int == INT_MAX) || parsed_int > max)
        ping_error(EC_USAGE, 0, "option value too big: %s", s);

    return parsed_int;
};

/* * ========================= STATIC: SET OPTIONS ======================== * */

bool    set_help_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (config->pcntlr_flag == PROG_CNTLR_DEFAULT)
        config->pcntlr_flag = PROG_CNTLR_HELP;
    return is_argument_expected(posarg.requirement);
}

bool    set_version_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (config->pcntlr_flag == PROG_CNTLR_DEFAULT)
        config->pcntlr_flag = PROG_CNTLR_VERSION;
    return is_argument_expected(posarg.requirement);
}

bool    set_usage_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (config->pcntlr_flag == PROG_CNTLR_DEFAULT)
        config->pcntlr_flag = PROG_CNTLR_USAGE;
    return is_argument_expected(posarg.requirement);
}

bool    set_verbose_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_verbose = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_ipv4_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_ipv4 = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_ipv6_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_ipv6 = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_flood_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_flood = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_numeric_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_numeric = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_ignore_routing_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_ignore_routing = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_debug_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->rtf_debug = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_preload_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->preload = parse_int_or_exit(posarg.arg, 0, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_count_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    // TODO: handle as size_t or unsigned ?
    config->max_sent_probes = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_timeout_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->timeout_secs = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

// bool    set_interval_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
//     assert(config);
//     if (!is_posarg_requirement_satisfied(posarg))
//         ping_error_options_argument_required(EC_USAGE, matched_opt);

//     // Need to handle double/float. To tired to do it right now. We'll see another day maybe.
//     config->interval_secs = parse_int_or_exit(posarg.arg, 1, INT_MAX);
//     return is_argument_expected(posarg.requirement);
// }

bool    set_linger_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->linger_secs = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_size_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->icmp_payload_size = parse_int_or_exit(posarg.arg, 0, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_pattern_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    const char  *non_hex_substr = strchr_non_hex(posarg.arg);
    if (non_hex_substr)
        ping_error(EC_USAGE, 0, "invalid pattern value (`%s' near `%s')", posarg.arg, non_hex_substr);
    
    config->hex_pattern = posarg.arg;
    return is_argument_expected(posarg.requirement);
}

bool    set_max_hop_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->hop_limit = parse_int_or_exit(posarg.arg, 1, 255);
    return is_argument_expected(posarg.requirement);
}

bool    set_type_of_system_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    config->type_of_system = parse_int_or_exit(posarg.arg, 0, 255);
    return is_argument_expected(posarg.requirement);
}

bool    set_ip_timestamp_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (strcmp(posarg.arg, "tsonly") == 0) {
        config->ip_timestamp_flag = IP_TIMESTAMP_TSONLY;
    } else if (strcmp(posarg.arg, "tsaddr") == 0) {
        config->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    } else {
        ping_error(EC_USAGE, 0, "unsupported timestamp type: %s\n", posarg.arg);
    }

    return is_argument_expected(posarg.requirement);
}

/* * ============================== EXTERNAL ============================== * */

const option_spec_t *get_options() {
    static const option_spec_t  options[OPTIONS_LENGTH] = {
        { { "help" }, "h?", ARG_NONE, "give this help list", set_help_opt }, // ❌
        { { "version" }, "V", ARG_NONE, "print program version", set_version_opt }, // ❌
        { { "verbose" }, "v", ARG_NONE, "verbose output", set_verbose_opt }, // ❌
        { { "ipv4" }, "4", ARG_NONE, "enable IPv4 support", set_ipv4_opt }, // ✅
        { { "ipv6" }, "6", ARG_NONE, "enable IPv6 support", set_ipv6_opt }, // ✅
        { { "usage" }, NULL, ARG_NONE, "give a short usage message", set_usage_opt }, // ❌
        { { "flood" }, "f", ARG_NONE, "flood ping (root only)", set_flood_opt }, // TODO: in ping
        { { "numeric" }, "n", ARG_NONE, "do not resolve host addresses", set_numeric_opt }, // TODO: in ping
        { { "ignore-routing" }, "r", ARG_NONE, "send directly to a host on an attached network", set_ignore_routing_opt }, // ✅
        { { "debug" }, "d", ARG_NONE, "set the SO_DEBUG option", set_debug_opt }, // ✅
        { { "preload" }, "l", ARG_REQUIRED, "send NUMBER packets as fast as possible before falling into normal mode of behavior (root only)", set_preload_opt }, // TODO: in ping
        { { "count" }, "c", ARG_REQUIRED, "stop after sending NUMBER packets", set_count_opt }, // TODO: in ping
        { { "timeout" }, "w", ARG_REQUIRED, "stop after N seconds", set_timeout_opt }, // TODO: in ping
        // { { "interval" }, "i", ARG_REQUIRED, "stop after sending NUMBER packets", set_interval_opt }, // TODO: in ping
        { { "linger" }, "W", ARG_REQUIRED, "number of seconds to wait for a response", set_linger_opt }, // TODO: in ping
        { { "size" }, "s", ARG_REQUIRED, "send NUMBER data octets", set_size_opt }, // TODO: in ping
        { { "pattern" }, "p", ARG_REQUIRED, "fill ICMP packet with given pattern (hex)", set_pattern_opt }, // TODO: in ping
        { { "ttl", "time-to-live" }, NULL, ARG_REQUIRED, "specify N as time-to-live", set_max_hop_opt }, // ✅
        { { "tos" }, "T", ARG_REQUIRED, "set type of service (TOS) to NUM", set_type_of_system_opt }, // ✅
        { { "ip-timestamp" }, NULL, ARG_REQUIRED, "IP timestamp of type FLAG, which is one of \"tsonly\" and \"tsaddr\"", set_ip_timestamp_opt }, // ❓
    };
    return options;
}
