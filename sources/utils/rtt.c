/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   rtt.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/30 18:20:55 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 14:25:17 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/**
 * @param count the number of values that have been averaged so far, including the new value.
*/
double  calc_cumulative_rtt_avg(const double prev_avg_rtt, const double new_rtt, const size_t count) {
    assert(count > 0);
    return prev_avg_rtt + (new_rtt - prev_avg_rtt) / MAX(count, 1);
}

double  calc_cumulative_rtt_smean(const double prev_smean, const double new_rtt, const size_t count) {
    assert(count > 0);
    return prev_smean + ((new_rtt * new_rtt) - prev_smean) / MAX(count, 1);
}

/** 
 * @param smean Mean of RTT squares.
 * @param mean Mean of RTTs.
 * @param count the number of RTT values that have been processed so far, including the new value.
 * @note Ref: https://unix.stackexchange.com/questions/223672/ping-statistics: sqrt(smean-mean²)
*/
double  calc_rtt_stddev(const double smean, const double mean, const size_t count) {
    const double    variance = smean - (mean * mean); // Rounding can make it slightly negative.

    return count > 0 && variance > 0.0 ? sqrt(variance) : 0.0;
}