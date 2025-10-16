/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   default_config.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/13 01:35:24 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 02:11:13 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    init_config(config_t *config) {
    if (!config)
        return;

    config->host_operand = NULL;
    config->pcntlr_flag = PROG_CNTLR_DEFAULT;

    config->preload = 0;
    config->timeout_secs = 10;
    config->linger_secs = 0;
    config->bytes_to_send = ICMP_DEFAULT_PAYLOAD_SIZE;
    config->hex_pattern = NULL;
    config->ttl = 0;
    config->type_of_system = 0;
    config->ip_timestamp_flag = IP_TIMESTAMP_TSADDR;
    config->runtime_flags = 0; // bitmask
}
