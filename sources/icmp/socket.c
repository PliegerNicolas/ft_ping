/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   socket.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 02:01:13 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 02:19:46 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "icmp.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

int set_icmp_socket_options(const config_t *config, const int sockfd) {
    assert(config && sockfd >= 0);

    // config->ttl == 0 means not configured.
    if (config->ttl > 0 && setsockopt(*sockfd, IPPROTO_IP, IP_TTL, &(config->ttl), sizeof(config->ttl))) {
        close(sockfd);
        // print err ?
        return -1;
    }

    
}
