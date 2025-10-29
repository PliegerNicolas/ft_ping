/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_icmp.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 20:16:55 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/29 18:39:22 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_ICMP_H
# define PING_ICMP_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <assert.h> // FOR: assert()
# include <errno.h> // FOR: errno
# include <stdbool.h> // FOR: bool
# include <unistd.h> // FOR: close()

# include <sys/types.h> // FOR: size_t, ssize_t, pid_t...
# include <sys/socket.h> // FOR: socket(), sendto(), recvfrom(), sockaddr ...
# include <netdb.h> // FOR: getaddrinfo(), addrinfo ...

# include <netinet/ip_icmp.h> // FOR: icmphdr
# include <netinet/icmp6.h> // FOR: icmp6_hdr
# include <netinet/ip6.h> // FOR: ip6_hdr

# include <sys/time.h> // FOR: timeval...
# include <time.h> // FOR: timespec, clock_gettime()...

/* Non libc */

/* Annexe headers */
# include "ping_error.h"
# include "ping_options.h"
# include "ping.h"

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* Protocols: IPv4 (RFC791), ICMP (RFC792) */

# define IP4_HEADER_SIZE (sizeof(struct ip))
# define IP4_MAX_PAYLOAD_SIZE (UINT16_MAX - IP4_HEADER_SIZE)

# define ICMP4_HEADER_SIZE (sizeof(struct icmphdr))
# define ICMP4_MAX_MESSAGE_SIZE (IP4_MAX_PAYLOAD_SIZE)
# define ICMP4_MIN_MESSAGE_SIZE (ICMP4_HEADER_SIZE + sizeof(struct timespec))
# define ICMP4_MAX_PAYLOAD_SIZE (ICMP4_MAX_MESSAGE_SIZE - ICMP4_HEADER_SIZE)
# define ICMP4_MIN_PAYLOAD_SIZE (sizeof(struct timespec))

/* Protocols: IPv6 (RFC8200), and ICMPv6 (RFC4443) */

# define IP6_HEADER_SIZE (sizeof(struct ip6_hdr))
# define IP6_MAX_PAYLOAD_SIZE (UINT16_MAX)

# define ICMP6_HEADER_SIZE (sizeof(struct icmp6_hdr))
# define ICMP6_MAX_MESSAGE_SIZE (IP6_MAX_PAYLOAD_SIZE)
# define ICMP6_MIN_MESSAGE_SIZE (ICMP6_HEADER_SIZE + sizeof(struct timespec))
# define ICMP6_MAX_PAYLOAD_SIZE (ICMP6_MAX_MESSAGE_SIZE - ICMP6_HEADER_SIZE)
# define ICMP6_MIN_PAYLOAD_SIZE (sizeof(struct timespec))

/* Protocols: common */

# define ICMP_MAX_MESSAGE_SIZE (MAX(ICMP4_MAX_MESSAGE_SIZE, ICMP6_MAX_MESSAGE_SIZE))
# define ICMP_MIN_MESSAGE_SIZE (MIN(ICMP4_MIN_MESSAGE_SIZE, ICMP6_MIN_MESSAGE_SIZE))
# define ICMP_MAX_PAYLOAD_SIZE (MAX(ICMP4_MAX_PAYLOAD_SIZE, ICMP6_MAX_PAYLOAD_SIZE))
# define ICMP_MIN_PAYLOAD_SIZE (MIN(ICMP4_MIN_PAYLOAD_SIZE, ICMP6_MIN_PAYLOAD_SIZE))

# define ICMP_DEFAULT_PAYLOAD_SIZE (56)

// // # define MAX_PATTERN_SIZE (16)
// // # define MAX_WAIT_SEC (10)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct config_s config_t; // cf. config.h
typedef struct ping_context_s pingctx_t; // cf. ping.h

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

# define HEADER_START 0
# define TIMESTAMP_START(icmp_echo_msg_builder) (icmp_echo_msg_builder->header_len)
# define PADDING_START
typedef struct icmp_echo_message_builder_s {
    // Builders
    int     (*upsert_header)(struct icmp_echo_message_builder_s *self, const int ai_family, const uint16_t ident);
    int     (*upsert_timestamp)(struct icmp_echo_message_builder_s *self);
    void    (*upsert_padding)(struct icmp_echo_message_builder_s *self, const char *hex_pattern);
    int     (*upsert_cksum)(struct icmp_echo_message_builder_s *self, const int ai_family);
    // ICMP header
    union {
        struct icmphdr      v4;
        struct icmp6_hdr    v6;
    } header;
    size_t  header_len;
    // Payload
    size_t  padding_offset;
    size_t  payload_len;
    // Message
    size_t  message_len;
    uint8_t message[ICMP_MAX_MESSAGE_SIZE]; // Can be problematic for some machines as it's big on stack.
} icmp_echo_msg_builder_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

// addrinfo.c

struct addrinfo         build_icmp_addrinfo_hints(const config_t *config);
bool                    is_addrinfo_icmp_capable(const int ai_family, const int ai_socktype, const int ai_protocol);

// socket.c

sock_t                  build_icmp_socket(const config_t *restrict config, const int ai_family, const int ai_socktype, int *last_errno);

// checksum.c

uint16_t                compute_checksum(const uint8_t *buffer, size_t len);

// encode_message.c

void                    init_icmp_echo_message_builder(icmp_echo_msg_builder_t *bldr, const size_t msg_len);

// decode_messabe.c

int                     decode_icmp_echo_reply(const struct msghdr *resp);

#endif // PING_ICMP_H