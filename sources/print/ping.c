/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/12 17:17:44 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/13 03:02:48 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "print.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    print_missing_host_operand(FILE *out) {
    assert(out);
    fprintf(out, "ping: missing host operand\n");
    print_launch_tips(out);
}

void    print_unknown_host_operand(FILE *out, const char *details) {
    assert(out);
    if (details)
        fprintf(out, "ping: unknown host (%s)\n", details);
    else
        fprintf(out, "ping: unknown host\n");
}