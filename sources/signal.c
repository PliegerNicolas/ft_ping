/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   signal.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/08 20:39:37 by nplieger          #+#    #+#             */
/*   Updated: 2026/01/22 08:32:19 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * ============================= GLOBAL VAR ============================= * */

volatile sig_atomic_t    g_stop_probing = false;

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    sigint_handler(int signum) {
    (void)signum;
    g_stop_probing = true;
}

bool    probing_stopped_manually() {
    return g_stop_probing == true;
}