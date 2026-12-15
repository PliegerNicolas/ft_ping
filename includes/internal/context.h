/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   context.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:58:47 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONTEXT_H
# define CONTEXT_H

/* *************************************************************************** */
/* *                           FORWARD DECLARATIONS                          * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Project headers */
# include "feature_macros.h"
# include "common.h"
# include "config.h"
# include "io.h"

/* Library headers */
# include <assert.h>
# include <time.h>
# include <unistd.h>

/* Third-party headers */

/* *************************************************************************** */
/* *                              PROJECT MACROS                             * */
/* *************************************************************************** */

/* ASSERTS */

/* PCTX */

# define ASSERT_PCTX(pctx) do { \
    assert(pctx); \
} while (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ================================ ENUMS ================================ * */

/* * ========================== STRUCTS & UNIONS =========================== * */

typedef struct pingctx_s {
    const struct config_s   *config;
    const uint16_t          ident;
    struct {
        struct {
            size_t  sent;
            size_t  received;
            size_t  duplicates;
            size_t  icmp_errors;
            size_t  corruptions;
        } probes;
        struct {
            struct timespec start_time;
            struct timespec linger_start_time;
            struct timespec last_sent_request_time; // TODO: could move this to req_t maybe.
        } timers;
        struct {
            int     last_received;
            size_t  samples;
            double  min;
            double  max;
            double  avg;
            double  smean;
        } rtt;
    } state;
    struct {
        /* Timeout */
        void    (*upsert_global_timeout_timer)(struct pingctx_s *self);
        bool    (*has_global_timeout_elapsed)(const struct pingctx_s *self);
        double  (*get_remaining_global_timeout_ms)(const struct pingctx_s *self);
        /* Interval/Pacing */
        void    (*upsert_pacing_interval_timer)(struct pingctx_s *self);
        double  (*get_remaining_pacing_interval_ms)(const struct pingctx_s *self);
        bool    (*has_pacing_interval_elapsed)(const struct pingctx_s *self);
        /* Linger */
        void    (*upsert_linger_period_timer)(struct pingctx_s *self);
        double  (*get_remaining_linger_period_ms)(const struct pingctx_s *self);
        bool    (*has_linger_period_elapsed)(const struct pingctx_s *self);
        /* Preload */
        bool    (*should_preload_requests)(const struct pingctx_s *self);
        /* Sent/Received */
        bool    (*has_sent_all_expected_requests)(const struct pingctx_s *self);
        bool    (*has_received_all_expected_responses)(const struct pingctx_s *self);
        bool    (*has_sent_at_least_one_request)(const struct pingctx_s *self);
        bool    (*has_received_at_least_one_response)(const struct pingctx_s *self);
        bool    (*response_supports_embedded_timespec)(const struct pingctx_s *self);
        /* Stats */
        void    (*upsert_rtt_stddev)(struct pingctx_s *self, const resp_t *resp);
        size_t  (*get_lost_packets)(const struct pingctx_s *self);
    } ops;
} pingctx_t;

/* *************************************************************************** */
/* *                        GLOBAL VARIABLES (EXTERN)                        * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ping_context.c */

pingctx_t   new_ping_context(const struct config_s *cfg);

#endif /* CONTEXT_H */
