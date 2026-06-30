/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   privileges.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 19:53:41 by nplieger          #+#    #+#             */
/*   Updated: 2026/06/30 12:15:30 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @brief Drops the effective ids to the real ids. */
void    drop_privileges() {
    // printf("Original privileges: euid=%d, egid=%d\n", geteuid(), getegid());

    if (setgroups(0, NULL) != 0 && errno != EPERM)
        ping_error(EC_ERROR, errno, "setgroups");

    if (setgid(getgid()) != 0)
        ping_error(EC_ERROR, errno, "setgid");

    if (setuid(getuid()) != 0)
        ping_error(EC_ERROR, errno, "setuid");

    // printf("Privileges dropped to euid=%d, egid=%d\n", geteuid(), getegid());
}
