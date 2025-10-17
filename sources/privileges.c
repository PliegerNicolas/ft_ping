/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   privileges.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 19:53:41 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/16 20:05:43 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

void    drop_privileges() {
    if (setuid(getuid()) != 0)
        ping_error(EXIT_FAILURE, errno, "setuid");
};

// printf("uid: %d, euid: %d\n", getuid(), geteuid());
// drop_privileges();
// printf("uid: %d, euid: %d\n", getuid(), geteuid());