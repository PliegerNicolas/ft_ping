/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/context.h"

/* * =============================== STATIC =============================== * */

/* Timeout */

static inline void  upsert_global_timeout_timer(struct pingctx_s *self) {
    ASSERT_PCTX(self);
    self->state.timers.start_time = monotonic_now();
}

static inline bool  has_global_timeout_elapsed(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.start_time, TIMESPEC_ZERO) > 0);

    if (self->config->timeout_s == ICMP_NO_TIMEOUT)
        return false;

    return timespec_expired(timespec_add(self->state.timers.start_time, ms_to_timespec(self->config->timeout_s * 1000.0)));
}

static inline double    get_remaining_global_timeout_ms(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.start_time, TIMESPEC_ZERO) > 0);

    if (self->config->timeout_s == ICMP_NO_TIMEOUT)
        return DBL_MAX;

    const struct timespec   now = monotonic_now();
    const struct timespec   expiry_time = timespec_add(self->state.timers.start_time, ms_to_timespec(self->config->timeout_s * 1000.0));

    if (timespec_cmp(now, expiry_time) >= 0)
        return 0.0;
    return timespec_to_ms(timespec_sub(expiry_time, now));
}

/* Interval */

static inline double    get_pacing_interval_s(const struct pingctx_s *self) {
    return self->config->rtf_flood ? ICMP_FLOOD_INTERVAL_S : self->config->interval_s;
}

static inline void  upsert_pacing_interval_timer(struct pingctx_s *self) {
    ASSERT_PCTX(self);
    self->state.timers.last_sent_request_time = monotonic_now();
}

static inline double    get_remaining_pacing_interval_ms(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    const struct timespec   now = monotonic_now();
    const struct timespec   current_interval_expiry_time = timespec_add(self->state.timers.last_sent_request_time, ms_to_timespec(get_pacing_interval_s(self) * 1000.0));

    if (timespec_cmp(now, current_interval_expiry_time) >= 0)
        return 0.0;
    return timespec_to_ms(timespec_sub(current_interval_expiry_time, now));
}

static inline bool  has_pacing_interval_elapsed(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);

    if (timespec_cmp(self->state.timers.last_sent_request_time, TIMESPEC_ZERO) <= 0)
        return true;

    const double    interval = get_pacing_interval_s(self);

    return timespec_expired(timespec_add(self->state.timers.last_sent_request_time, ms_to_timespec(interval * 1000.0)));
}

/* Linger */

static inline void  upsert_linger_period_timer(struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.last_sent_request_time, TIMESPEC_ZERO) > 0);
    self->state.timers.linger_start_time = self->state.timers.last_sent_request_time; // inetutils2.0 uses `timespec_now()`. iputils uses `last_sent_probe_time`
}

static inline double    get_remaining_linger_period_ms(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.linger_start_time, TIMESPEC_ZERO) > 0);

    const struct timespec   now = monotonic_now();
    const struct timespec   current_interval_expiry_time = timespec_add(self->state.timers.linger_start_time, ms_to_timespec(self->config->linger_s * 1000.0));

    if (timespec_cmp(now, current_interval_expiry_time) >= 0)
        return 0.0;
    return timespec_to_ms(timespec_sub(current_interval_expiry_time, now));
}

static inline bool  has_linger_period_elapsed(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    assert(timespec_cmp(self->state.timers.linger_start_time, TIMESPEC_ZERO) > 0);

    return timespec_expired(timespec_add(self->state.timers.linger_start_time, ms_to_timespec(self->config->linger_s * 1000.0)));
}

/* Preload */

static inline bool  should_preload_requests(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    return self->state.probes.sent < self->config->preload;
}

/* Responses */

static inline bool  has_sent_all_expected_requests(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    return self->config->count != ICMP_INFINITE_MAX_PROBES && self->state.probes.sent >= self->config->count;
}

/** @note ICMP errors answer probes too: no reply will follow them. */
static inline bool  has_received_all_expected_responses(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    return self->config->count != ICMP_INFINITE_MAX_PROBES && self->state.probes.received + self->state.probes.icmp_errors >= self->config->count;
}

static inline bool  has_sent_at_least_one_request(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    return self->state.probes.sent > 0;
}

static inline bool  has_received_at_least_one_response(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    return self->state.probes.received > 0;
}

static inline bool  response_supports_embedded_timespec(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    return self->config->size >= sizeof(struct timespec);
}

/* Stats */

static inline void  upsert_rtt_stddev(struct pingctx_s *self, const resp_t *resp) {
    ASSERT_PCTX(self);
    ASSERT_RESPONSE(resp);
    assert(timespec_cmp(resp->timers.rcvd_time, TIMESPEC_ZERO) > 0);

    if (!response_supports_embedded_timespec(self))
        return;
    if (timespec_cmp(resp->timers.rcvd_time, TIMESPEC_ZERO) <= 0 || timespec_cmp(resp->timers.sent_time, TIMESPEC_ZERO) <= 0 || timespec_cmp(resp->timers.rcvd_time, resp->timers.sent_time) <= 0)
        return;

    const double    rtt = timespec_to_ms(timespec_sub(resp->timers.rcvd_time, resp->timers.sent_time));
    self->state.rtt.samples++;
    self->state.rtt.min = MIN(self->state.rtt.min, rtt);
    self->state.rtt.max = MAX(self->state.rtt.max, rtt);
    self->state.rtt.avg = calc_cumulative_rtt_avg(self->state.rtt.avg, rtt, self->state.rtt.samples);
    self->state.rtt.smean = calc_cumulative_rtt_smean(self->state.rtt.smean, rtt, self->state.rtt.samples);
}

static inline size_t    get_lost_packets(const struct pingctx_s *self) {
    ASSERT_PCTX(self);
    if (self->state.probes.sent == 0 || self->state.probes.received > self->state.probes.sent)
        return 0;
    return self->state.probes.sent - self->state.probes.received;
}

/* * ============================== EXTERNAL ============================== * */

pingctx_t   new_ping_context(const struct config_s *cfg) {
    assert(cfg);

    return (pingctx_t) {
        .config = cfg,
        .ident = getpid() & 0xFFFF,
        .state.rtt = {
            .last_received = 0,
            .samples = 0,
            .min = DBL_MAX,
            .max = DBL_MIN,
            .avg = 0.0,
            .smean = 0.0,
        },
        .ops = {
            /* Timeout */
            .upsert_global_timeout_timer = upsert_global_timeout_timer,
            .has_global_timeout_elapsed = has_global_timeout_elapsed,
            .get_remaining_global_timeout_ms = get_remaining_global_timeout_ms,
            /* Interval/Pacing */
            .upsert_pacing_interval_timer = upsert_pacing_interval_timer,
            .get_remaining_pacing_interval_ms = get_remaining_pacing_interval_ms,
            .has_pacing_interval_elapsed = has_pacing_interval_elapsed,
            /* Linger */
            .upsert_linger_period_timer = upsert_linger_period_timer,
            .get_remaining_linger_period_ms = get_remaining_linger_period_ms,
            .has_linger_period_elapsed = has_linger_period_elapsed,
            /* Preload */
            .should_preload_requests = should_preload_requests,
            /* Sent/Received */
            .has_sent_all_expected_requests = has_sent_all_expected_requests,
            .has_received_all_expected_responses = has_received_all_expected_responses,
            .has_sent_at_least_one_request = has_sent_at_least_one_request,
            .has_received_at_least_one_response = has_received_at_least_one_response,
            .response_supports_embedded_timespec = response_supports_embedded_timespec,
            /* Stats */
            .upsert_rtt_stddev = upsert_rtt_stddev,
            .get_lost_packets = get_lost_packets,
        },
    };
}
