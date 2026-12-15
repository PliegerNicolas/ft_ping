/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   double.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/12 22:55:02 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/22 10:25:03 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

const char  *parse_double(const char *s, double *out) {
    double  value;
    char    *endptr;
    
    if (!s || !out)
        return (errno = EINVAL), NULL;

    errno = 0;
    value = strtod(s, &endptr);

    if (s == endptr || *endptr != '\0')
        return (errno = EINVAL), endptr;

    if (errno == ERANGE) {
        if (value == HUGE_VAL)
            *out = HUGE_VAL;
        else if (value == -HUGE_VAL)
            *out = -HUGE_VAL;
        else if (value != 0.0 && value > 0.0 && value < DBL_MIN)
            *out = DBL_MIN;
        else if (value != 0.0 && value < 0.0 && value > -DBL_MIN)
            *out = -DBL_MIN;
        return endptr;
    }

    *out = value;
    return NULL;
}

bool    is_nan(double value) {
    return value != value;
}