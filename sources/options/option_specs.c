/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   option_specs.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 03:19:41 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 02:11:36 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "options.h"

/* * =============================== STATIC =============================== * */

/* Set options: common */

static inline void exit_on_missing_arg(const matched_opt_t matched_opt, const posarg_t posarg) {
    if (!is_posarg_requirement_satisfied(posarg)) {
        print_argument_required(stderr, matched_opt);
        exit(EXIT_FAILURE);
    }
}

static int  parse_int_or_exit(const char *s, const int min, const int max) {
    assert(s);
    int         parsed_int;
    const char  *invalid_substr = parse_int(s, &parsed_int);

    if (errno == EINVAL) {
        print_invalid_value(stderr, NULL, s, invalid_substr);
        exit (EXIT_FAILURE);
    }

    if ((errno == ERANGE && parsed_int == INT_MIN) || parsed_int < min) {
        fprintf(stderr, "ping: option value too small: %s\n", s);
        exit (EXIT_FAILURE);
    }

    if ((errno == ERANGE && parsed_int == INT_MAX) || parsed_int > max) {
        fprintf(stderr, "ping: option value too big: %s\n", s);
        exit (EXIT_FAILURE);
    }

    return parsed_int;
};

/* Set options */

bool    set_help_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    if (config->pcntlr_flag == PROG_CNTLR_DEFAULT)
        config->pcntlr_flag = PROG_CNTLR_HELP;
    return is_argument_expected(posarg.requirement);
}

bool    set_version_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    if (config->pcntlr_flag == PROG_CNTLR_DEFAULT)
        config->pcntlr_flag = PROG_CNTLR_VERSION;
    return is_argument_expected(posarg.requirement);
}

bool    set_usage_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    if (config->pcntlr_flag == PROG_CNTLR_DEFAULT)
        config->pcntlr_flag = PROG_CNTLR_USAGE;
    return is_argument_expected(posarg.requirement);
}

bool    set_verbose_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->runtime_flags |= RUNTIME_FLAG_VERBOSE;
    return is_argument_expected(posarg.requirement);
}

bool    set_ipv4_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->runtime_flags |= RUNTIME_FLAG_IPV4;
    return is_argument_expected(posarg.requirement);
}

bool    set_ipv6_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->runtime_flags |= RUNTIME_FLAG_IPV6;
    return is_argument_expected(posarg.requirement);
}

bool    set_flood_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->runtime_flags |= RUNTIME_FLAG_FLOOD;
    return is_argument_expected(posarg.requirement);
}

bool    set_numeric_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->runtime_flags |= RUNTIME_FLAG_NUMERIC;
    return is_argument_expected(posarg.requirement);
}

bool    set_ignore_routing_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->runtime_flags |= RUNTIME_FLAG_IGNORE_ROUTING;
    return is_argument_expected(posarg.requirement);
}

bool    set_preload_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->preload = parse_int_or_exit(posarg.arg, 0, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_timeout_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->timeout_secs = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_linger_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->linger_secs = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_size_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->linger_secs = parse_int_or_exit(posarg.arg, 1, INT_MAX);
    return is_argument_expected(posarg.requirement);
}

bool    set_pattern_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    const char  *non_hex_substr = strchr_non_hex(posarg.arg);
    if (non_hex_substr) {
        print_invalid_value(stderr, "pattern", posarg.arg, non_hex_substr);
        exit(EXIT_FAILURE);
    }
    
    config->hex_pattern = posarg.arg;
    return is_argument_expected(posarg.requirement);
}

bool    set_time_to_live_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->ttl = parse_int_or_exit(posarg.arg, 1, 255);
    return is_argument_expected(posarg.requirement);
}

bool    set_type_of_system_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    config->ip_timestamp_flag = parse_int_or_exit(posarg.arg, 0, 255);
    return is_argument_expected(posarg.requirement);
}

bool    set_ip_timestamp_opt(config_t *config, const matched_opt_t matched_opt, const posarg_t posarg) {
    assert(config);
    exit_on_missing_arg(matched_opt, posarg);

    if (strcmp(posarg.arg, "tsonly") == 0) {
        config->ip_timestamp_flag = IP_TIMESTAMP_TSONLY;
    } else if (strcmp(posarg.arg, "tsaddr") == 0) {
        config->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    } else {
        print_unsupported_type(stderr, "timestamp", posarg.arg);
        exit(EXIT_FAILURE);
    }

    return is_argument_expected(posarg.requirement);
}

/* * ============================== EXTERNAL ============================== * */

const option_spec_t *get_options() {
    static const option_spec_t  options[OPTIONS_LENGTH] = {
        { { "help" }, "h?", ARG_NONE, "give this help list", set_help_opt },
        { { "version" }, "V", ARG_NONE, "print program version", set_version_opt },
        { { "verbose" }, "v", ARG_NONE, "verbose output", set_verbose_opt },
        { { "ipv4" }, "4", ARG_NONE, "enable IPv4 support", set_ipv4_opt },
        { { "ipv6" }, "6", ARG_NONE, "enable IPv6 support", set_ipv6_opt },
        { { "usage" }, NULL, ARG_NONE, "give a short usage message", set_usage_opt },
        { { "flood" }, "f", ARG_NONE, "flood ping (root only)", set_flood_opt },
        { { "numeric" }, "n", ARG_NONE, "do not resolve host addresses", set_numeric_opt },
        { { "ignore-routing" }, "r", ARG_NONE, "send directly to a host on an attached network", set_ignore_routing_opt },
        { { "preload" }, "l", ARG_REQUIRED, "send NUMBER packets as fast as possible before falling into normal mode of behavior (root only)", set_preload_opt },
        { { "timeout" }, "w", ARG_REQUIRED, "stop after N seconds", set_timeout_opt },
        { { "linger" }, "W", ARG_REQUIRED, "number of seconds to wait for a response", set_linger_opt },
        { { "size" }, "s", ARG_REQUIRED, "send NUMBER data octets", set_size_opt },
        { { "pattern" }, "p", ARG_REQUIRED, "fill ICMP packet with given pattern (hex)", set_pattern_opt },
        { { "ttl", "time-to-live" }, NULL, ARG_REQUIRED, "specify N as time-to-live", set_time_to_live_opt },
        { { "tos" }, "T", ARG_REQUIRED, "set type of service (TOS) to NUM", set_type_of_system_opt },
        { { "ip-timestamp" }, NULL, ARG_REQUIRED, "IP timestamp of type FLAG, which is one of \"tsonly\" and \"tsaddr\"", set_ip_timestamp_opt },
    };
    return options;
}
