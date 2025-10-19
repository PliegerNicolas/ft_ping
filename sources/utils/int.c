/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   int.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/09 16:13:10 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 19:21:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_utils.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

const char  *parse_int(const char *s, int *out) {
    long    value;
    char    *endptr;
    
    if (!s || !out) {
        errno = EINVAL;
        return NULL;
    }

    value = strtol(s, &endptr, 10);

    if(*endptr != '\0') {
        errno = EINVAL;
        return endptr;
    }

    if (value > INT_MAX) {
        errno = ERANGE;
        *out = INT_MAX;
        return endptr;
    }
    else if (value < INT_MIN) {
        errno = ERANGE;
        *out = INT_MIN;
        return endptr;
    }

    *out = (int)value;
    return NULL;
}
