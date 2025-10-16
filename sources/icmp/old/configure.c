/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   configure.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/13 01:17:08 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 00:22:56 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

// /**
//  * @param runtime_flags Refers to `config.runtime_flags`.
//  * @return AF_UNSPEC || AF_INET || AF_INET6
// */
// int configure_ai_family(const uint32_t runtime_flags) {
//     static const int    rtflags_to_ai_family[4] = {
//         [0b00] = AF_UNSPEC,
//         [0b01] = AF_INET,
//         [0b10] = AF_INET6,
//         [0b11] = AF_UNSPEC,
//     };

//     const unsigned idx = 0 |
//         ((runtime_flags & RUNTIME_FLAG_IPV4) != 0) << 0 |
//         ((runtime_flags & RUNTIME_FLAG_IPV6) != 0) << 1;

//     return rtflags_to_ai_family[idx];
// }

// /**
//  * @param runtime_flags Refers to `config.runtime_flags`.
//  * @return AI_ADDRCONFIG || AI_ADDRCONFIG | AI_NUMERICHOST
// */
// int configure_ai_flags(const uint32_t runtime_flags) {
//     static const int    rtflags_to_ai_flags[4] = {
//         [0b0] = 0,
//         [0b1] = AI_NUMERICHOST,
//     };

//     const unsigned idx = 0 |
//         ((runtime_flags & RUNTIME_FLAG_NUMERIC) != 0) << 0;

//     return AI_ADDRCONFIG | rtflags_to_ai_flags[idx];
// }
