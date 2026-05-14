/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_macros.h                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/29 21:50:06 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/14 16:48:26 by nplieger         ###   ########.fr       */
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

# define ICMP4_MAX_PAYLOAD_SIZE (ICMP4_MAX_MESSAGE_SIZE - ICMP4_HEADER_SIZE)
# define ICMP4_MIN_PAYLOAD_SIZE (0)
# define ICMP4_MIN_ERROR_PAYLOAD_SIZE (IP4_HEADER_SIZE + 8)
# define ICMP4_MAX_ERROR_PAYLOAD_SIZE (ICMP4_MAX_PAYLOAD_SIZE)

# define ICMP4_MAX_MESSAGE_SIZE (IP4_MAX_PAYLOAD_SIZE)
# define ICMP4_MIN_MESSAGE_SIZE (ICMP4_HEADER_SIZE)
# define ICMP4_MIN_ERROR_MESSAGE_SIZE (ICMP4_HEADER_SIZE + ICMP4_MIN_ERROR_PAYLOAD_SIZE)
# define ICMP4_MAX_ERROR_MESSAGE_SIZE (ICMP4_MAX_MESSAGE_SIZE)

# define ICMP4_MAX_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_MAX_MESSAGE_SIZE)
# define ICMP4_MIN_PACKET_SIZE (IP4_HEADER_SIZE + ICMP4_HEADER_SIZE)

# define ICMPV4_MAX_SEQNUM_VALUE (1 << (8 * sizeof(((struct icmphdr *)0)->un.echo.sequence)))
# define ICMPV4_MIN_SEQNUM_VALUE (0)

/* Protocol: ICMPv6 (RFC4443) */

# define ICMP6_HEADER_SIZE (sizeof(struct icmp6_hdr))

# define ICMP6_MAX_PAYLOAD_SIZE (ICMP6_MAX_MESSAGE_SIZE - ICMP6_HEADER_SIZE)
# define ICMP6_MIN_PAYLOAD_SIZE (0)
# define ICMP6_MIN_ERROR_PAYLOAD_SIZE (IP6_HEADER_SIZE)
# define ICMP6_MAX_ERROR_PAYLOAD_SIZE (ICMP6_MAX_PAYLOAD_SIZE)

# define ICMP6_MAX_MESSAGE_SIZE (IP6_MAX_PAYLOAD_SIZE)
# define ICMP6_MIN_MESSAGE_SIZE (ICMP6_HEADER_SIZE + 0)
# define ICMP6_MIN_ERROR_MESSAGE_SIZE (ICMP6_HEADER_SIZE + IP6_HEADER_SIZE)
# define ICMP6_MAX_ERROR_MESSAGE_SIZE (ICMP6_MAX_MESSAGE_SIZE)

# define ICMP6_MAX_PACKET_SIZE (IP6_HEADER_SIZE + ICMP6_MAX_MESSAGE_SIZE)
# define ICMP6_MIN_PACKET_SIZE (IP6_HEADER_SIZE + ICMP6_HEADER_SIZE)

# define ICMPV6_MAX_SEQNUM_VALUE (1 << (8 * sizeof(((struct icmp6_hdr *)0)->icmp6_seq)))
# define ICMPV6_MIN_SEQNUM_VALUE (0)

/* Protocols: common */

# define ICMP_MIN_HEADER_SIZE (MIN(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))
# define ICMP_MAX_HEADER_SIZE (MAX(ICMP4_HEADER_SIZE, ICMP6_HEADER_SIZE))

# define ICMP_MIN_PAYLOAD_SIZE (MIN(ICMP4_MIN_PAYLOAD_SIZE, ICMP6_MIN_PAYLOAD_SIZE))
# define ICMP_MAX_PAYLOAD_SIZE (MAX(ICMP4_MAX_PAYLOAD_SIZE, ICMP6_MAX_PAYLOAD_SIZE))
# define ICMP_MIN_ERROR_PAYLOAD_SIZE (MIN(ICMP4_MIN_ERROR_PAYLOAD_SIZE, ICMP6_MIN_ERROR_PAYLOAD_SIZE))
# define ICMP_MAX_ERROR_PAYLOAD_SIZE (MAX(ICMP4_MAX_ERROR_PAYLOAD_SIZE, ICMP6_MAX_ERROR_PAYLOAD_SIZE))

# define ICMP_MIN_MESSAGE_SIZE (MIN(ICMP4_MIN_MESSAGE_SIZE, ICMP6_MIN_MESSAGE_SIZE))
# define ICMP_MAX_MESSAGE_SIZE (MAX(ICMP4_MAX_MESSAGE_SIZE, ICMP6_MAX_MESSAGE_SIZE))
# define ICMP_MIN_ERROR_MESSAGE_SIZE (MIN(ICMP4_MIN_ERROR_MESSAGE_SIZE, ICMP6_MIN_ERROR_MESSAGE_SIZE))
# define ICMP_MAX_ERROR_MESSAGE_SIZE (MAX(ICMP4_MAX_ERROR_MESSAGE_SIZE, ICMP6_MAX_ERROR_MESSAGE_SIZE))

# define ICMP_MIN_PACKET_SIZE (MIN(ICMP4_MIN_PACKET_SIZE, ICMP6_MIN_PACKET_SIZE))
# define ICMP_MAX_PACKET_SIZE (MAX(ICMP4_MAX_PACKET_SIZE, ICMP6_MAX_PACKET_SIZE))

# define ICMP_MAX_SEQNUM_VALUE (MAX(ICMPV4_MAX_SEQNUM_VALUE, ICMPV6_MAX_SEQNUM_VALUE))
# define ICMP_MIN_SEQNUM_VALUE (MIN(ICMPV4_MIN_SEQNUM_VALUE, ICMPV6_MIN_SEQNUM_VALUE))

/* Other */

# define ICMP_MSG_CONTROL_SIZE (512)

/* Option utils */

# define ICMP_INFINITE_MAX_PROBES (0)
# define ICMP_NO_TIMEOUT (0)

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