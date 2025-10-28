/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_context.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/28 07:32:23 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

// int set_currtime(struct timespec *ts, int *last_errno) {
//     assert(ts);
//     assert(last_errno);
//     if (clock_gettime(CLOCK_MONOTONIC, ts) == 0)
//         return 0;
//     *last_errno = errno;
//     return -1;
// }

// /**
//  * @return `0` if lhts == rhts; `1` if lhts > rhts; `-1` if lths < rhts;
// */
// int timespec_cmp(const struct timespec *lhts, const struct timespec *rhts) {
//     assert(lhts);
//     assert(rhts);
//     if (lhts->tv_sec != rhts->tv_sec)
//         return (lhts->tv_sec > rhts->tv_sec) ? 1 : -1;
//     if (lhts->tv_nsec != rhts->tv_nsec)
//         return (lhts->tv_nsec > rhts->tv_nsec) ? 1 : -1;
//     return 0;
// }

// int timespec_add(const struct timespec *ts, int seconds, int *last_errno) {
//     assert(ts);
//     assert(last_errno);

//     TIME_MAX
    

//     *last_errno = EOVERFLOW;
// }

// static struct timespec  timespec_sub(struct timespec *out, struct timespec *in) {
    
// }

// static struct timespec   calc_timeout_time(const int timeout_s) {
//     struct timespec now;

//     if (clock_gettime(, &ts) < 0) {
//         exit(1); // TODO
//     }

    
// }

// static struct timespec   calc_linger_time(const int linger_s) {
//     struct timespec now;

//     if (clock_gettime(, &ts) < 0) {
//         exit(1); // TODO
//     }

    
// }

/* * ============================== EXTERNAL ============================== * */

pingctx_t   init_ping_context(const config_t *config, const sock_t *sock, const struct addrinfo *ai) {
    assert(config && sock && ai);
    assert(sock->fd >= 0);

    pingctx_t   ctx = {
        // Socket
        .socket = sock,
        // Destination address
        .dest = {
            .addr = *((struct sockaddr_storage *)ai->ai_addr),
            .addrlen = ai->ai_addrlen,
        },
        // Immutable state (configuration)
        .config = {
            .ident = getpid(),
            .max_probes = config->max_sent_probes,
            .payload_size = config->icmp_payload_size >= 0 ? config->icmp_payload_size : ICMP_DEFAULT_PAYLOAD_SIZE,
            .preload = config->preload,
            .hex_pattern = config->hex_pattern ? config->hex_pattern : "0123456789abcdef",
            .linger_s = 0, // TODO
            .timout_s = 0, // TODO
        },
        // Mutable state (statistics)
        .stats = {
            .tavg = 0,
            .tmax = 0,
            .tmin = 0,
        },
        // Ping runtime modes
        .modes = 0,
    };

    // modes bitmask
    ctx.mode_verbose = config->rtf_flood;
    ctx.mode_flood = config->rtf_flood;
    ctx.mode_numeric = config->rtf_numeric;

    return ctx;
}