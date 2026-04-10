/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dump.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/10 23:28:45 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/10 23:35:32 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    iphdr_dump(const int ai_family, const uint8_t *iphdr_buffer, const size_t iphdr_buffer_len) {
    assert(ai_family == AF_INET || ai_family == AF_INET6);
    assert(iphdr_buffer);
    assert(iphdr_buffer_len >= get_iphdr_size(ai_family));

// IP Hdr Dump:
//  4500 0054 127f 4000 3f01 b1dd ac13 0002 3625 9512 
// Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src	Dst	Data
//  4  5  00 0054 127f   2 0000  3f  01 b1dd 172.19.0.2  54.37.149.18 


    switch(ai_family) {
        case AF_INET:

            break;
        case AF_INET6:
            break;
        default:
            errno = EAFNOSUPPORT;
            break;
    }

    printf("IP Hdr Dump:\n");
    printf(" 4500 0054 1482 4000 3f01 afda ac13 0002 3625 9512\n");   
    printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src	Dst	Data\n");
    printf(" 4  5  00 0054 1482   2 0000  3f  01 afda 172.19.0.2  54.37.149.18\n");
}