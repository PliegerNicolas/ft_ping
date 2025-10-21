/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   default.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/13 01:35:24 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/21 03:24:38 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_config.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    init_config(config_t *restrict config) {
    if (!config)
        return;

    config->host_operand = NULL;
    config->pcntlr_flag = PROG_CNTLR_DEFAULT;

    config->preload = 0;
    config->timeout_secs = 10;
    // config->interval_secs = 0;
    config->linger_secs = 0;
    config->count = 0;
    config->bytes_to_send = 0;
    config->hex_pattern = NULL;
    config->hop_limit = 0;
    config->type_of_system = 0;
    config->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    config->runtime_flags = 0; // bitmask
}
