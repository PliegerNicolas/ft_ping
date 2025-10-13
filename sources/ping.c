/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/12 18:38:59 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/14 03:21:31 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

// 2. **Resolve provided `host_operand` and select best matching desttination address.**. ICMP operates over IP, so only IPv4 (AF_INET) or IPv6 (AF_INET6) addresses are valid.
// 3. **Create and configure the source socket based on parsed options.** Use `SOCK_RAW` for full control, or `SOCK_DGRAM` as a fallback for unprivileged operation.
// 4. **Build the ICMP Echo Request message**. If not provided by the OS network stack, build the IP datagram using this ICMP message as its payload.
// 5. **Send the IP datagram to the target**.
// 6. **Wait for a reply or any other halting condition.**
// 7. **Compute the round-trip time (RTT) and display the result**.
// 8. **Repeat until the end condition is met or a SIGINT is received (Ctrl+C)**.


/* * =============================== STATIC =============================== * */

// ping: unknown protocol icmp.
// fprintf (stderr, "ping: Lacking privilege for icmp socket.\n");
// fprintf (stderr, "ping: %s\n", strerror (errno));
// fprintf (stderr, "packet too short (%d bytes) from %s\n", n,
// fprintf (stderr, "checksum mismatch from %s\n",

/* * ============================== EXTERNAL ============================== * */

volatile sig_atomic_t   ping_running = true;

static void handle_sigint(int sig) {
    (void)sig;
    ping_running = false;
}

static void send_icmp_echo_request() {
    printf("ping\n");
}

static void receive_icmp_echo_reply() {
    printf("pong\n");
}

int ping(const config_t *config) {
    assert(config);

    target_t    icmp_target;

    if (!config->host_operand)
        return print_missing_host_operand(stderr), EXIT_FAILURE;

    icmp_target = resolve_icmp_target(config->host_operand, config->runtime_flags);
    if (icmp_target.socket.fd < 0)
        return print_invalid_icmp_target(stderr, icmp_target.err_code), EXIT_FAILURE;

    signal(SIGINT, handle_sigint);

    while(ping_running) {
        send_icmp_echo_request();
        receive_icmp_echo_reply();
    }

    signal(SIGINT, SIG_DFL);

    return EXIT_SUCCESS;
}