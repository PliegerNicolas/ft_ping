/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   posarg.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 23:47:29 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/19 19:21:36 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/options.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

bool    is_argument_expected(const posarg_req_t posarg_requirement) {
    return posarg_requirement != ARG_NONE;
}


bool    is_posarg_requirement_satisfied(const posarg_t posarg) {
    return posarg.requirement == ARG_NONE || posarg.arg != NULL;
}
