/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/12 18:38:59 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/13 03:04:56 by nplieger         ###   ########.fr       */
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

/* * ============================== EXTERNAL ============================== * */

//TODO: better func name.
// TODO. return target instead of fd to keep the IP addr after free on stack.

static int  resolve_host_operand(const char *host_operand, const uint32_t runtime_flags) {
    assert(host_operand);

    int             fd = -1;
    struct addrinfo *addrinfos = NULL;
    struct addrinfo hints = {
        .ai_family = configure_ai_family(runtime_flags),
        .ai_socktype = 0,
        .ai_protocol = 0,
        .ai_flags = configure_ai_flags(runtime_flags),
    };

    if (getaddrinfo(host_operand, NULL, &hints, &addrinfos) != 0)
        return -1;

    for (struct addrinfo *ai = addrinfos; ai != NULL; ai = ai->ai_next) {
        fd = create_icmp_socket(ai);
        if (fd >= 0)
            break;
    }

    freeaddrinfo(addrinfos);
    return fd;
}

int ping(const config_t *config) {
    assert(config);

    if (!config->host_operand)
        return print_missing_host_operand(stderr), EXIT_FAILURE;

    const int   fd = resolve_host_operand(config->host_operand, config->runtime_flags); // TODO: better fnc name
    printf("fd: %d\n", fd);

    if (fd < 0)
        return print_unknown_host_operand(stderr, DEBUG ? strerror(errno) : NULL), EXIT_FAILURE;

    return EXIT_SUCCESS;
}
