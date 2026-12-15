/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   set.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 03:19:41 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/config.h"

/* * =============================== STATIC =============================== * */

static int  parse_int_in_range(const char *s, const int min, const int max, int *out) {
    assert(s);
    assert(out);
    const char  *invalid_substr = parse_int(s, out);

    if (errno == EINVAL)
        return ping_error(0, 0, "invalid value (`%s' near `%s')", s, invalid_substr), -1;

    if ((errno == ERANGE && *out == INT_MIN) || *out < min)
        return ping_error(0, 0, "option value too small: %s", s), -1;

    if ((errno == ERANGE && *out == INT_MAX) || *out > max)
        return ping_error(0, 0, "option value too big: %s", s), -1;

    return 0;
}

static int  parse_double_in_range(const char *s, const double min, const double max, double *out) {
    assert(s);
    assert(out);
    const char  *invalid_substr = parse_double(s, out);

    if (errno == EINVAL)
        return ping_error(0, 0, "invalid value (`%s' near `%s')", s, invalid_substr), -1;

    if (isnan(*out)) // NaN fails every comparison below.
        return ping_error(0, 0, "invalid value (`%s' near `%s')", s, s), -1;

    if ((errno == ERANGE && *out == -HUGE_VAL) || *out < min)
        return ping_error(0, 0, "option value too small: %s", s), -1;

    if ((errno == ERANGE && *out == HUGE_VAL) || *out > max)
        return ping_error(0, 0, "option value too big: %s", s), -1;

    return 0;
}

static int  set_pcntlr_flag_once(struct config_s *cfg, const prog_cntlr_flag_t flag) {
    assert(cfg);
    if (cfg->pcntlr_flag == PROG_CNTLR_DEFAULT)
        cfg->pcntlr_flag = flag;
    return 0;
}

/* * ============================== EXTERNAL ============================== * */

// `config_s.host_operand`

int set_cfg_host(struct config_s *cfg, const char *val) {
    assert(cfg);
    assert(val);
    if (!cfg->host_operand)
        cfg->host_operand = val;
    return 0;
}

// `config_s.pcntlr_flag`

int set_cfg_help(struct config_s *cfg, const char *val) {
    (void)val;
    return set_pcntlr_flag_once(cfg, PROG_CNTLR_HELP);
}

int set_cfg_version(struct config_s *cfg, const char *val) {
    (void)val;
    return set_pcntlr_flag_once(cfg, PROG_CNTLR_VERSION);
}

int set_cfg_usage(struct config_s *cfg, const char *val) {
    (void)val;
    return set_pcntlr_flag_once(cfg, PROG_CNTLR_USAGE);
}

// `config_s.preload`

int set_cfg_preload(struct config_s *cfg, const char *val) {
    assert(cfg);
    int parsed;

    if (parse_int_in_range(val, 0, INT_MAX, &parsed) < 0)
        return -1;
    if (getuid() != 0 && parsed > ICMP_MAX_USER_PRELOAD)
        ping_error(EC_ERROR, 0, "cannot set preload to value greater than %d: %d", ICMP_MAX_USER_PRELOAD, parsed);
    cfg->preload = parsed;
    return 0;
}

// `config_s.count`

int set_cfg_count(struct config_s *cfg, const char *val) {
    assert(cfg);
    int parsed;

    if (parse_int_in_range(val, 1, INT_MAX, &parsed) < 0)
        return -1;
    cfg->count = parsed;
    return 0;
}

// `config_s.timeout_s`

int set_cfg_timeout(struct config_s *cfg, const char *val) {
    assert(cfg);
    return parse_int_in_range(val, 1, INT_MAX, &cfg->timeout_s);
}

// `config_s.linger_s`

int set_cfg_linger(struct config_s *cfg, const char *val) {
    assert(cfg);
    return parse_int_in_range(val, ICMP_MIN_LINGER_S, INT_MAX, &cfg->linger_s);
}

// `config_s.interval_s`

int set_cfg_interval(struct config_s *cfg, const char *val) {
    assert(cfg);
    double  parsed;

    if (parse_double_in_range(val, 0.0, INT_MAX, &parsed) < 0)
        return -1;
    if (getuid() != 0 && parsed < ICMP_MIN_USER_INTERVAL_S)
        return ping_error(0, 0, "option value too small: %s", val), -1;
    if (cfg->rtf_flood)
        return ping_error(0, 0, "-f and -i incompatible options"), -1;
    cfg->interval_s = parsed;
    cfg->rtf_interval = true;
    return 0;
}

// `config_s.size`

int set_cfg_size(struct config_s *cfg, const char *val) {
    assert(cfg);
    int parsed;

    if (parse_int_in_range(val, 0, MIN(ICMP_MAX_PAYLOAD_SIZE, INT_MAX), &parsed) < 0)
        return -1;
    cfg->size = parsed;
    return 0;
}

// `config_s.pattern`

int set_cfg_pattern(struct config_s *cfg, const char *val) {
    assert(cfg);
    assert(val);
    const char  *non_hex_substr = strchr_non_hex(val);

    if (non_hex_substr)
        return ping_error(0, 0, "invalid pattern value (`%s' near `%s')", val, non_hex_substr), -1;
    cfg->hex_pattern = val;
    return 0;
}

// `config_s.ttl`

int set_cfg_time_to_live(struct config_s *cfg, const char *val) {
    assert(cfg);
    int parsed;

    if (parse_int_in_range(val, 1, 255, &parsed) < 0)
        return -1;
    cfg->time_to_live = parsed;
    return 0;
}

// `config_s.tos`

int set_cfg_type_of_service(struct config_s *cfg, const char *val) {
    assert(cfg);
    int parsed;

    if (parse_int_in_range(val, 0, 255, &parsed) < 0)
        return -1;
    cfg->type_of_service = parsed;
    return 0;
}

// `config_s.ip_timestamp_flag`

int set_cfg_ip_timestamp(struct config_s *cfg, const char *val) {
    assert(cfg);
    assert(val);

    if (strcmp(val, "tsonly") == 0)
        cfg->ip_timestamp_flag = IP_TIMESTAMP_TSONLY;
    else if (strcmp(val, "tsaddr") == 0)
        cfg->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    else
        return ping_error(0, 0, "unsupported timestamp type: %s", val), -1;
    return 0;
}

// `config_s.runtime_flags`

int set_cfg_verbose(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    cfg->rtf_verbose = true;
    return 0;
}

int set_cfg_ipv4(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    if (cfg->rtf_ipv6)
        return ping_error(0, 0, "cannot specify both IPv4 and IPv6"), -1;
    cfg->rtf_ipv4 = true;
    return 0;
}

int set_cfg_ipv6(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    if (cfg->rtf_ipv4)
        return ping_error(0, 0, "cannot specify both IPv4 and IPv6"), -1;
    cfg->rtf_ipv6 = true;
    return 0;
}

int set_cfg_flood(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    if (getuid() != 0)
        ping_error(EC_ERROR, 0, "cannot flood; minimal interval allowed for user is %dms", (int)(ICMP_MIN_USER_INTERVAL_S * 1000));
    if (cfg->rtf_interval)
        return ping_error(0, 0, "-f and -i incompatible options"), -1;
    cfg->rtf_flood = true;
    return 0;
}

int set_cfg_numeric(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    cfg->rtf_numeric = true;
    return 0;
}

int set_cfg_ignore_routing(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    cfg->rtf_ignore_routing = true;
    return 0;
}

int set_cfg_debug(struct config_s *cfg, const char *val) {
    assert(cfg);
    (void)val;
    cfg->rtf_debug = true;
    return 0;
}
