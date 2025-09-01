/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   config.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 15:45:26 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 03:18:52 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    print_config(const config_t *config) {
    if (!config)
        return;

    printf("host_operand: %s\n", config->host_operand);
    printf("is_root: %s\n", config->is_root ? "true" : "false");

    printf("preload: %d\n", config->preload);
    printf("timeout_secs (timeout): %d\n", config->timeout_secs);
    printf("linger_secs (linger): %d\n", config->linger_secs);
    printf("hex_pattern (pattern): %s\n", config->hex_pattern);
    printf("max_router_hops (time-to-live): %d\n", config->max_router_hops);
    printf("ip_timestamp_flag (ip-timestamp): %d\n", config->ip_timestamp_flag);

    printf("pcntlr_flag: %d\n", config->pcntlr_flag);
    printf("runtime_flags: %d\n", config->runtime_flags);
}

