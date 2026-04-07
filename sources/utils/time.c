/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/08 20:52:48 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/07 22:21:09 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_utils.h"

# define NSEC_SEC_EQUIVALENT 1000000000L

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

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

/** @warning Risk of loosing precision for nanoseconds and absolute timestamps (CLOCK_REALTIME). */
double  timespec_to_ms(struct timespec ts) {
    return ((double)ts.tv_sec * 1000.0) + ((double)ts.tv_nsec / 1000000.0);
}

/** @note This function returns a `CLOCK_MONOTONIC` based `struct timespec`. */
struct timespec now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts;
}

/** @note Rounds value up to the nearest millisecond. */
int calc_remaining_ms(const struct timespec *start, double duration_ms) {
    assert(start);
    const double    elapsed_ms = timespec_to_ms(timespec_sub(*start, now()));
    const int       remaining_ms = (int)CEIL(duration_ms - elapsed_ms);
    return remaining_ms;
}
