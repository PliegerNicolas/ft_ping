/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   defaults.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/13 23:34:34 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/config.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    config_set_defaults(struct config_s *restrict cfg) {
    if (!cfg)
        return;

    cfg->pcntlr_flag = PROG_CNTLR_DEFAULT;
    cfg->host_operand = NULL;
    cfg->count = ICMP_DEFAULT_MAX_PROBES;
    cfg->timeout_s = ICMP_DEFAULT_TIMEOUT_S;
    cfg->linger_s = ICMP_DEFAULT_LINGER_S;
    cfg->interval_s = ICMP_DEFAULT_INTERVAL_S;
    cfg->preload = ICMP_DEFAULT_PRELOAD;
    cfg->size = ICMP_DEFAULT_PAYLOAD_SIZE;
    cfg->hex_pattern = ICMP_DEFAULT_HEX_PATTERN;
    cfg->time_to_live = ICMP_DEFAULT_TTL;
    cfg->type_of_service = ICMP_DEFAULT_TOS;
    cfg->ip_timestamp_flag = ICMP_DEFAULT_IP_TIMESTAMP_FLAG;
    cfg->runtime_flags = 0;
}
