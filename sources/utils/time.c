/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/08 20:52:48 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/24 14:50:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

# define NSEC_SEC_EQUIVALENT 1000000000L

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note This function returns a `CLOCK_REALTIME` based `struct timespec`. */
/** @note Wall clock: comparable with the kernel's `SO_TIMESTAMPNS`, so only for RTTs. */
struct timespec timespec_now() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts;
}

/** @note Unaffected by clock changes: for deadlines. */
struct timespec monotonic_now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts;
}

/** @warning Risk of loosing precision for nanoseconds and absolute timestamps (CLOCK_REALTIME). */
double  timespec_to_ms(struct timespec ts) {
    return ((double)ts.tv_sec * 1000.0) + ((double)ts.tv_nsec / 1000000.0);
}

struct timespec ms_to_timespec(const double ms) {
    assert(ms >= 0.0);
    return (struct timespec) {
        .tv_sec = (time_t)(ms / 1000.0),
        .tv_nsec = (long)((ms - ((double)((time_t)(ms / 1000.0)) * 1000.0)) * 1000000.0)
    };
}

struct timespec timespec_add(struct timespec left_operand, struct timespec right_operand) {
    struct timespec sum;

    sum.tv_sec = left_operand.tv_sec + right_operand.tv_sec;
    sum.tv_nsec = left_operand.tv_nsec + right_operand.tv_nsec;
    if (sum.tv_nsec >= NSEC_SEC_EQUIVALENT) {
        sum.tv_sec += 1;
        sum.tv_nsec -= NSEC_SEC_EQUIVALENT; 
    }
    return sum;
}

struct timespec timespec_sub(struct timespec right_operand, struct timespec left_operand) {
    struct timespec diff;

    diff.tv_sec = right_operand.tv_sec - left_operand.tv_sec;
    diff.tv_nsec = right_operand.tv_nsec - left_operand.tv_nsec;
    if (diff.tv_nsec < 0) {
        diff.tv_sec -= 1;
        diff.tv_nsec += NSEC_SEC_EQUIVALENT; 
    }
    return diff;
}

int timespec_cmp(struct timespec left_operand, struct timespec right_operand) {
    if (left_operand.tv_sec > right_operand.tv_sec)
        return 1;
    else if (left_operand.tv_sec < right_operand.tv_sec)
        return -1;
    else
        return (left_operand.tv_nsec > right_operand.tv_nsec) - (left_operand.tv_nsec < right_operand.tv_nsec);
}

bool    timespec_expired(const struct timespec expiry_time) {
    return timespec_cmp(monotonic_now(), expiry_time) >= 0;
}
