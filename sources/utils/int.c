/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   int.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/09 16:13:10 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/12 23:40:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

const char  *parse_int(const char *s, int *out) {
    long    value;
    char    *endptr;
    
    if (!s || !out)
        return (errno = EINVAL), NULL;

    errno = 0;
    value = strtol(s, &endptr, 10); // strtoi no available everywhere.

    if (s == endptr || *endptr != '\0')
        return (errno = EINVAL), endptr;

    if ((errno == ERANGE && value == LONG_MAX) || value > INT_MAX) {
        *out = INT_MAX;
        return (errno = ERANGE), endptr;
    } else if ((errno == ERANGE && value == LONG_MIN) || value < INT_MIN) {
        *out = INT_MIN;
        return (errno = ERANGE), endptr;
    }

    *out = (int)value;
    return NULL;
}
