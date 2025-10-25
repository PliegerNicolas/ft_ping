/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   config.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/25 06:08:13 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 06:11:09 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_options.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    init_default_config(config_t *restrict config) {
    if (!config)
        return;

    config->host_operand = NULL;
    config->pcntlr_flag = PROG_CNTLR_DEFAULT;

    config->preload = 0;
    config->timeout_secs = 10;
    // config->interval_secs = 0;
    config->linger_secs = 0;
    config->max_sent_probes = 0;
    config->icmp_payload_size = 56;
    config->hex_pattern = NULL;
    config->hop_limit = 0;
    config->type_of_system = 0;
    config->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    config->runtime_flags = 0; // bitmask
}
