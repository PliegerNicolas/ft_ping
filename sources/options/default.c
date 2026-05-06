/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   default.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/13 23:34:34 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/02 15:37:21 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_options.h"
#include "ping_icmp.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    set_default_options(options_t *restrict options) {
    if (!options)
        return;

    options->pcntlr_flag = PROG_CNTLR_DEFAULT;
    options->host_operand = NULL;
    options->count = ICMP_DEFAULT_MAX_PROBES;
    options->timeout_s = ICMP_DEFAULT_TIMEOUT_S;
    options->linger_s = ICMP_DEFAULT_LINGER_S;
    options->interval_s = ICMP_DEFAULT_INTERVAL_S;
    options->preload = ICMP_DEFAULT_PRELOAD;
    options->size = ICMP_DEFAULT_PAYLOAD_SIZE;
    options->hex_pattern = ICMP_DEFAULT_HEX_PATTERN;
    options->time_to_live = ICMP_DEFAULT_TTL;
    options->type_of_service = ICMP_DEFAULT_TOS;
    options->ip_timestamp_flag = ICMP_DEFAULT_IP_TIMESTAMP_FLAG;
    options->runtime_flags = 0;
}
