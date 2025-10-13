/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/12 17:17:44 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/14 03:07:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "print.h"

/* * =============================== STATIC =============================== * */

static inline void  print_unknown_host_operand(FILE *out) {
    assert(out);
    fprintf(out, "ping: unknown host\n");
}

static inline void  print_not_enough_privileges(FILE *out) {
    assert(out);

    #if DEBUG
        fprintf(out, "ping: Lacking privilege for icmp socket. Have you considered:\n");
        fprintf(out, "- Adding your user to the 'ping' group for unprivileged DGRAM ICMP sockets.\n");
        fprintf(out, "- Granting CAP_NET_RAW capabilities to this executable.\n");
        fprintf(out, "- Running as euid 0 (root).\n");
    #else
        fprintf(out, "ping: Lacking privilege for icmp socket\n");
    #endif
}

/* * ============================== EXTERNAL ============================== * */

void    print_missing_host_operand(FILE *out) {
    assert(out);
    fprintf(out, "ping: missing host operand\n");
    print_launch_tips(out);
}

/** @param target_errcode Matches errno codes (refers to `target_t.err_code`). */
void    print_invalid_icmp_target(FILE *out, const int target_errcode) {
    switch(target_errcode) {
        case 0:
            fprintf(out, "ping: unknown host\n");
            break;
        case EPERM:
        case EACCES:
            print_not_enough_privileges(out);
            break;
        case EPROTONOSUPPORT:
        case EAFNOSUPPORT:
            fprintf(out, "ping: Lacking privilege for icmp socket\n");
            break;
        default:
            fprintf(out, "ping: %s\n", strerror(target_errcode));
            break;
    }
}
