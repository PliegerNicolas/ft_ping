/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   specs.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 03:19:41 by nplieger          #+#    #+#             */
/*   Updated: 2026/06/30 14:08:22 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/options.h"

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

static double    parse_double_or_exit(const char *s, const double min, const double max) {
    assert(s);
    double       parsed_double;
    const char  *invalid_substr = parse_double(s, &parsed_double);

    if (errno == EINVAL)
        ping_error(EC_USAGE, 0, "invalid value (`%s' near `%s')", s, invalid_substr);

    if ((errno == ERANGE && parsed_double == -HUGE_VAL) || parsed_double < min)
        ping_error(EC_USAGE, 0, "option value too small: %s", s);

    if ((errno == ERANGE && parsed_double == HUGE_VAL) || parsed_double > max)
        ping_error(EC_USAGE, 0, "option value too big: %s", s);

    return parsed_double;
}

/* * ========================= STATIC: SET OPTIONS ======================== * */

// `options_t.pcntlr_flag`

bool    set_help_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (options->pcntlr_flag == PROG_CNTLR_DEFAULT)
        options->pcntlr_flag = PROG_CNTLR_HELP;
    return is_argument_expected(posarg.requirement);
}

bool    set_version_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (options->pcntlr_flag == PROG_CNTLR_DEFAULT)
        options->pcntlr_flag = PROG_CNTLR_VERSION;
    return is_argument_expected(posarg.requirement);
}

bool    set_usage_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (options->pcntlr_flag == PROG_CNTLR_DEFAULT)
        options->pcntlr_flag = PROG_CNTLR_USAGE;
    return is_argument_expected(posarg.requirement);
}

// `options_t.preload`

bool    set_preload_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->preload = parse_int_or_exit(posarg.arg, 0, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

// `options_t.count`

bool    set_count_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->count = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

// `options_t.timeout_s`

bool    set_timeout_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->timeout_s = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

// `options_t.linger_s`

bool    set_linger_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->linger_s = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

// `options_t.interval_s`

bool    set_interval_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->interval_s = parse_double_or_exit(posarg.arg, 0.0, HUGE_VAL);
    return is_argument_expected(posarg.requirement);
}

// `options_t.size`

bool    set_size_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->size = parse_int_or_exit(posarg.arg, 0, MIN(ICMP_MAX_PAYLOAD_SIZE, INT_MAX));
    return is_argument_expected(posarg.requirement);
}

// `options_t.pattern`

bool    set_pattern_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    const char  *non_hex_substr = strchr_non_hex(posarg.arg);
    if (non_hex_substr)
        ping_error(EC_USAGE, 0, "invalid pattern value (`%s' near `%s')", posarg.arg, non_hex_substr);
    
    options->hex_pattern = posarg.arg;
    return is_argument_expected(posarg.requirement);
}

// `options_t.ttl`

bool    set_time_to_live_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->time_to_live = parse_int_or_exit(posarg.arg, 1, 255);
    return is_argument_expected(posarg.requirement);
}

// `options_t.tos`

bool    set_type_of_service_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->type_of_service = parse_int_or_exit(posarg.arg, 0, 255);
    return is_argument_expected(posarg.requirement);
}

// `options_t.ip_timestamp_flag`

bool    set_ip_timestamp_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (strcmp(posarg.arg, "tsonly") == 0) {
        options->ip_timestamp_flag = IP_TIMESTAMP_TSONLY;
    } else if (strcmp(posarg.arg, "tsaddr") == 0) {
        options->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    } else {
        ping_error(EC_USAGE, 0, "unsupported timestamp type: %s\n", posarg.arg);
    }

    return is_argument_expected(posarg.requirement);
}

// `options_t.runtime_flags`

bool    set_verbose_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->rtf_verbose = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_ipv4_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (options->rtf_ipv6)
        ping_error(EC_USAGE, 0, "cannot specify both IPv4 and IPv6");
    options->rtf_ipv4 = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_ipv6_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    if (options->rtf_ipv4)
        ping_error(EC_USAGE, 0, "cannot specify both IPv4 and IPv6");
    options->rtf_ipv6 = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_flood_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->rtf_flood = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_numeric_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->rtf_numeric = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_ignore_routing_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->rtf_ignore_routing = true;
    return is_argument_expected(posarg.requirement);
}

bool    set_debug_opt(options_t *options, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(options);
    if (!is_posarg_requirement_satisfied(posarg))
        ping_error_options_argument_required(EC_USAGE, matched_opt);

    options->rtf_debug = true;
    return is_argument_expected(posarg.requirement);
}

/* * ============================== EXTERNAL ============================== * */

const option_spec_t *get_options() {
    static const option_spec_t  options[OPTIONS_LENGTH] = {
        // `options_t.pcntlr_flag`
        { { "help" }, "h?", ARG_NONE, ARG_TYPE_NONE, "Give this help list", set_help_opt }, // ✅
        { { "version" }, "V", ARG_NONE, ARG_TYPE_NONE, "Print program version", set_version_opt }, // ✅
        { { "usage" }, NULL, ARG_NONE, ARG_TYPE_NONE, "Give a short usage message", set_usage_opt }, // ✅
        // `options_t.preload`
        { { "preload" }, "l", ARG_REQUIRED, ARG_TYPE_NBR, "Send NUMBER packets as fast as possible before falling into normal mode of behavior (root only)", set_preload_opt }, // ✅ (ensure root only though)
        // `options_t.count`
        { { "count" }, "c", ARG_REQUIRED, ARG_TYPE_NBR, "Stop after sending NUMBER ICMP packets", set_count_opt }, // ✅
        // `options_t.timeout_s`
        { { "timeout" }, "w", ARG_REQUIRED, ARG_TYPE_NBR, "Stop after N seconds", set_timeout_opt }, // ✅
        // `options_t.linger_s`
        { { "linger" }, "W", ARG_REQUIRED, ARG_TYPE_NBR, "Number of seconds to wait for a response", set_linger_opt }, // ✅
        // `options_t.interval_s`
        { { "interval" }, "i", ARG_REQUIRED, ARG_TYPE_NBR, "wait NUMBER seconds between sending each packet", set_interval_opt }, // ✅
        // `options_t.size`
        { { "size" }, "s", ARG_REQUIRED, ARG_TYPE_NBR, "Send NUMBER data octets", set_size_opt }, // ✅
        // `options_t.pattern`
        { { "pattern" }, "p", ARG_REQUIRED, ARG_TYPE_STR, "Fill ICMP packet with given pattern (hex)", set_pattern_opt }, // ✅
        // `options_t.time_to_live`
        { { "ttl", "time-to-live" }, NULL, ARG_REQUIRED, ARG_TYPE_NBR, "Specify N as time-to-live", set_time_to_live_opt }, // ✅ // DOESN'T SHOW ERROR ATTENTION
        // `options_t.type_of_service`
        { { "tos" }, "T", ARG_REQUIRED, ARG_TYPE_NBR, "Set type of service (TOS) to NUM", set_type_of_service_opt }, // ✅
        // `options_t.ip_timestamp_flag`
        { { "ip-timestamp" }, NULL, ARG_REQUIRED, ARG_TYPE_ENUM, "IP timestamp of type FLAG, which is one of \"tsonly\" or \"tsaddr\"", set_ip_timestamp_opt }, // ❌
        // `options_t.runtime_flags`
        { { "verbose" }, "v", ARG_NONE, ARG_TYPE_NONE, "Verbose output", set_verbose_opt }, // ❓ Depends on error management. 
        { { "ipv4" }, "4", ARG_NONE, ARG_TYPE_NONE, "Use IPv4", set_ipv4_opt }, // ✅
        { { "ipv6" }, "6", ARG_NONE, ARG_TYPE_NONE, "Use IPv6", set_ipv6_opt }, // ✅
        { { "flood" }, "f", ARG_NONE, ARG_TYPE_NONE, "Flood ping (root only)", set_flood_opt }, // ✅
        { { "numeric" }, "n", ARG_NONE, ARG_TYPE_NONE, "Do not resolve host addresses", set_numeric_opt }, // ✅
        { { "ignore-routing" }, "r", ARG_NONE, ARG_TYPE_NONE, "Send directly to a host on an attached network", set_ignore_routing_opt }, // ✅
        { { "debug" }, "d", ARG_NONE, ARG_TYPE_NONE, "Set the SO_DEBUG option", set_debug_opt }, // ✅
    };
    return options;
}
