/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_ip.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/04 12:43:34 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/15 00:19:15 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PING_IP_H
# define PING_IP_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* Annexe headers */
# include "ping_context.h"
# include "ping_icmp.h"

/* libc */
# include <stdint.h>
# include <stddef.h>

# include <sys/socket.h>

/* Non libc */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* ASSERTS */

# define ASSERT_IPHDR(iphdr) do { \
    assert(iphdr); \
} while (0)

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

typedef struct pingctx_s pingctx_t;
typedef struct icmpresp_s icmpresp_t;

/* * ================================ ENUMS ================================ * */

/* * =============================== UNIONS ================================ * */

union iphdr_u {
    struct iphdr    v4;
    struct ip6_hdr  v6;
};

/* * =============================== STRUCTS =============================== * */

typedef struct iphdr_s {
    union iphdr_u   header;
    size_t          header_len;
    size_t          options_len;
} iphdr_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

/* ./auciliary_data.c */

void    parse_msghdr_anciliary_data(pingctx_t *pctx, icmpresp_t *icmpresp);
void    parse_iphdr_anciliary_data(const pingctx_t *pctx, const iphdr_t *iphdr, icmpresp_t *icmpresp);

/* ./header.c */

size_t  infer_min_iphdr_size(const int ai_family);
iphdr_t build_iphdr(const pingctx_t *pctx, const uint8_t *buffer, const size_t buffer_len);

#endif // PING_IP_H