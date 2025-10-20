/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   privileges.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 19:53:41 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/20 13:38:11 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    drop_privileges() {
    if (setuid(getuid()) != 0)
        ping_error(EC_ERROR, errno, "setuid");
}

// printf("uid: %d, euid: %d\n", getuid(), geteuid());
// drop_privileges();
// printf("uid: %d, euid: %d\n", getuid(), geteuid());