/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/20 22:40:14 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 00:51:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"
#include "internal/cli.h"

// Ping works if one of the following is true:
// 1. Kernel supports unprivileged DGRAM ICMP and user is in ping_group_range.
// 2. Executable or user has CAP_NET_RAW.
// 3. Executable runs with euid = 0 (either setuid root or executed by root).

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

// 2. **Resolve provided `host_operand` and select best matching desttination address.**. ICMP operates over IP, so only IPv4 (AF_INET) or IPv6 (AF_INET6) addresses are valid.
// 3. **Create and optionsure the source socket based on parsed options.** Use `SOCK_RAW` for full control, or `SOCK_DGRAM` as a fallback for unprivileged operation.
// 4. **Build the ICMP Echo Request message**. If not provided by the OS network stack, build the IP datagram using this ICMP message as its payload.
// 5. **Send the IP datagram to the target**.
// 6. **Wait for a reply or any other halting condition.**
// 7. **Compute the round-trip time (RTT) and display the result**.
// 8. **Repeat until the end condition is met or a SIGINT is received (Ctrl+C)**.

int main(int argc, char *argv[]) {
    struct config_s cfg;
    int             status;

    config_set_defaults(&cfg);
    status = cli_parse_args(&cfg, argc, argv);
    if (status != EC_SUCCESS)
        return status;

    switch (cfg.pcntlr_flag) {
        case PROG_CNTLR_DEFAULT:
            return ping(&cfg);
        case PROG_CNTLR_HELP:
            return put_help(), EC_SUCCESS;
        case PROG_CNTLR_USAGE:
            return put_usage(), EC_SUCCESS;
        case PROG_CNTLR_VERSION:
            return put_version(), EC_SUCCESS;
        default:
            ping_error(EC_ERROR, 0, "unknown pcntlr_flag value in switch-case statement: %d", cfg.pcntlr_flag);
    }
}
