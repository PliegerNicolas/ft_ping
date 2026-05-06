/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_macros.h                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:50:06 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/02 15:36:50 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#ifndef PING_MACROS_H
# define PING_MACROS_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers */

/* libc */
#include <stdint.h>

# include <netinet/ip.h>
# include <netinet/ip6.h>

# include <netinet/ip_icmp.h>
# include <netinet/icmp6.h>

/* Non libc */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

// - ICMP payload: data after the ICMP header.
// - ICMP message: ICMP header + ICMP payload.
// - ICMP packet: IP header + ICMP message + ICMP payload.

/* Protocol: IPv4 (RFC791) */

# define IP4_HEADER_SIZE (sizeof(struct iphdr))
# define IP4_MAX_PAYLOAD_SIZE (UINT16_MAX - IP4_HEADER_SIZE)

/* Protocols: IPv6 (RFC8200) */

# define IP6_HEADER_SIZE (sizeof(struct ip6_hdr))
# define IP6_MAX_PAYLOAD_SIZE (UINT16_MAX)

/* Protocol: ICMP (RFC792) */

# define ICMP4_HEADER_SIZE (sizeof(struct icmphdr))
# define ICMP4_MAX_MESSAGE_SIZE (IP4_MAX_PAYLOAD_SIZE)
# define ICMP4_MIN_MESSAGE_SIZE (ICMP4_HEADER_SIZE)
# define ICMP4_MAX_PAYLOAD_SIZE (ICMP4_MAX_MESSAGE_SIZE - ICMP4_HEADER_SIZE)
# define ICMP4_MIN_PAYLOAD_SIZE (0)
# define ICMP4_MAX_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_MAX_MESSAGE_SIZE)
# define ICMPV4_MAX_SEQNUM_VALUE (1 << (8 * sizeof(((struct icmphdr *)0)->un.echo.sequence)))

/* Protocol: ICMPv6 (RFC4443) */

# define ICMP6_HEADER_SIZE (sizeof(struct icmp6_hdr))
# define ICMP6_MAX_MESSAGE_SIZE (IP6_MAX_PAYLOAD_SIZE)
# define ICMP6_MIN_MESSAGE_SIZE (ICMP6_HEADER_SIZE + 0)
# define ICMP6_MAX_PAYLOAD_SIZE (ICMP6_MAX_MESSAGE_SIZE - ICMP6_HEADER_SIZE)
# define ICMP6_MIN_PAYLOAD_SIZE (0)
# define ICMP6_MAX_PACKET_SIZE (IP6_HEADER_SIZE + ICMP6_MAX_MESSAGE_SIZE)
# define ICMPV6_MAX_SEQNUM_VALUE (1 << (8 * sizeof(((struct icmp6_hdr *)0)->icmp6_seq)))

/* Protocols: common */

# define ICMP_MIN_HEADER_SIZE (MIN(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))
# define ICMP_MAX_HEADER_SIZE (MAX(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))
# define ICMP_MIN_MESSAGE_SIZE (MIN(ICMP4_MIN_MESSAGE_SIZE, ICMP6_MIN_MESSAGE_SIZE))
# define ICMP_MAX_MESSAGE_SIZE (MAX(ICMP4_MAX_MESSAGE_SIZE, ICMP6_MAX_MESSAGE_SIZE))
# define ICMP_MIN_PAYLOAD_SIZE (MIN(ICMP4_MIN_PAYLOAD_SIZE, ICMP6_MIN_PAYLOAD_SIZE))
# define ICMP_MAX_PAYLOAD_SIZE (MAX(ICMP4_MAX_PAYLOAD_SIZE, ICMP6_MAX_PAYLOAD_SIZE))
# define ICMP_MAX_PACKET_SIZE (MAX(ICMP4_MAX_PACKET_SIZE, ICMP6_MAX_PACKET_SIZE))
# define ICMP_MIN_SEQNUM_VALUE (MIN(ICMPV4_MAX_SEQNUM_VALUE, ICMPV6_MAX_SEQNUM_VALUE))
# define ICMP_MAX_SEQNUM_VALUE (MAX(ICMPV4_MAX_SEQNUM_VALUE, ICMPV6_MAX_SEQNUM_VALUE))

# define ICMP_MSG_CONTROL_SIZE (512)

/* Option utils */

# define ICMP_INFINITE_MAX_PROBES (0)
# define ICMP_NO_TIMEOUT (0)

/* Default option values */

# define ICMP_DEFAULT_MAX_PROBES (ICMP_INFINITE_MAX_PROBES)
# define ICMP_DEFAULT_TIMEOUT_S (ICMP_NO_TIMEOUT)
# define ICMP_DEFAULT_LINGER_S (10)
# define ICMP_DEFAULT_PRELOAD (0)
# define ICMP_DEFAULT_INTERVAL_S (1.0f)
# define ICMP_DEFAULT_PAYLOAD_SIZE (64 - ICMP_MAX_HEADER_SIZE)
# define ICMP_DEFAULT_HEX_PATTERN (NULL)
# define ICMP_DEFAULT_TTL (0) // 0 means the kernel default TTL.
# define ICMP_DEFAULT_TOS (0) // 0 means the kernel default TOS/DSCP.
# define ICMP_DEFAULT_IP_TIMESTAMP_FLAG (IP_TIMESTAMP_TSADDR)

/* Min option values */

# define ICMP_MIN_MAX_PROBES (0)
# define ICMP_MIN_TIMEOUT_S (1)
# define ICMP_MIN_LINGER_S (1)
# define ICMP_MIN_PRELOAD (0)
# define ICMP_MIN_INTERVAL_S (0.010f)

/* Max option values */

# define ICMP_MAX_MAX_PROBES (UINT_MAX)
# define ICMP_MAX_TIMEOUT_S (INT_MAX)
# define ICMP_MAX_LINGER_S (10)
# define ICMP_MAX_PRELOAD (UINT_MAX)
# define ICMP_MAX_INTERVAL_S (DBL_MAX)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

typedef enum exit_codes_e {
    EC_SUCCESS  = 0,
    EC_NO_REPLY = 1,
    EC_ERROR    = 2,
    EC_USAGE    = 64, // cf. <sysexits.h>
} exit_codes_t;

/* * =============================== STRUCTS =============================== * */

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

#endif // PING_MACROS_H