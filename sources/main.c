/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/20 22:40:14 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/13 03:03:48 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

// 2. **Resolve provided `host_operand` and select best matching desttination address.**. ICMP operates over IP, so only IPv4 (AF_INET) or IPv6 (AF_INET6) addresses are valid.
// 3. **Create and configure the source socket based on parsed options.** Use `SOCK_RAW` for full control, or `SOCK_DGRAM` as a fallback for unprivileged operation.
// 4. **Build the ICMP Echo Request message**. If not provided by the OS network stack, build the IP datagram using this ICMP message as its payload.
// 5. **Send the IP datagram to the target**.
// 6. **Wait for a reply or any other halting condition.**
// 7. **Compute the round-trip time (RTT) and display the result**.
// 8. **Repeat until the end condition is met or a SIGINT is received (Ctrl+C)**.

int main(int argc, char *argv[]) {
    const config_t  config = parse_args(argc, argv);

    switch (config.pcntlr_flag) {
        case PROG_CNTLR_DEFAULT:
            return ping(&config);
        case PROG_CNTLR_HELP:
            // print_help
            return EXIT_SUCCESS;
        case PROG_CNTLR_USAGE:
            // print_usage
            return EXIT_SUCCESS;
        case PROG_CNTLR_VERSION:
            // print_version
            return EXIT_SUCCESS;
        default:
            fprintf(stderr, "ping: internal error: invalid pcntlr_flag.\n");
            return EXIT_FAILURE;
    }
}
