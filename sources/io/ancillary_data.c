/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ancillary_data.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/22 15:51:50 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/22 16:29:03 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    parse_msghdr_anciliary_data(pingio_t *pio, resp_t *resp) {
    ASSERT_PIO(pio);
    ASSERT_RESPONSE(resp);

    for (struct cmsghdr *c = CMSG_FIRSTHDR(&pio->msghdr); c; c = CMSG_NXTHDR(&pio->msghdr, c)) {
        const void      *data = CMSG_DATA(c);
        const size_t    data_len = c->cmsg_len > CMSG_LEN(0) ? (c->cmsg_len - CMSG_LEN(0)) : 0;

        switch (c->cmsg_level) {
            case IPPROTO_IP:
                switch(c->cmsg_type) {
                    case IP_TTL: {
                        int hop_limit;
                        if (data_len >= sizeof(hop_limit)) {
                            memcpy(&hop_limit, data, sizeof(hop_limit));
                            resp->ancillary_data.hop_limit = (uint8_t)hop_limit;
                        }
                        break;
                    }
                    default:
                        break;
                }
                break;
            case IPPROTO_IPV6:
                switch(c->cmsg_type) {
                    case IPV6_HOPLIMIT: {
                        int hop_limit;
                        if (data_len >= sizeof(hop_limit)) {
                            memcpy(&hop_limit, data, sizeof(hop_limit));
                            resp->ancillary_data.hop_limit = (uint8_t)hop_limit;
                        }
                        break;
                    }
                    default:
                        break;
                }
                break;
            case SOL_SOCKET:
                switch(c->cmsg_type) {
                    case SCM_TIMESTAMPNS: {
                        struct timespec ts;
                        if (data_len >= sizeof(ts)) {
                            memcpy(&ts, data, sizeof(ts));
                            resp->ancillary_data.packet_rcvd_time = ts;
                        }
                        break;
                    }
                    // case SCM_TIMESTAMP: {
                    //     struct timeval  tv;
                    //     if (data_len >= sizeof(tv)) {
                    //         memcpy(&tv, data, sizeof(tv));
                    //         resp->ancillary_data.packet_rcvd_time.tv_sec = tv.tv_sec;
                    //         resp->ancillary_data.packet_rcvd_time.tv_nsec = tv.tv_usec * 1000;
                    //     }
                    // }
                    default:
                        break;
                }
                break;
            default:
                break;
        }
    }
}
