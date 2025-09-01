/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   config.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 03:13:05 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 03:17:38 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

config_t    set_default_config() {
    return (config_t) {
        .host_operand = NULL,
        .is_root = false,

        .preload = 0,
        .timeout_secs = 10,
        .linger_secs = 0,
        .hex_pattern = NULL,
        .max_router_hops = 0,
        .type_of_system = 0,
        .ip_timestamp_flag = IP_TIMESTAMP_TSADDR,

        .pcntlr_flag = PROG_CNTLR_DEFAULT,
        .runtime_flags = 0,
    };
};
