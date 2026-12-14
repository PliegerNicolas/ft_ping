/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   char.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/09 16:24:48 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/12 22:15:22 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/common.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

bool    is_digit_char(const int c) {
    return ((unsigned)(c - '0')) < 10;
}

bool    is_alpha_char(const int c) {
    return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z'));
}

int to_lower(const int c) {
    return c | (1 << 5);
}

bool    is_hex_char(const int c) {
    return is_digit_char(c) || ((unsigned)(c | (1 << 5)) - 'a') < 6;
}

