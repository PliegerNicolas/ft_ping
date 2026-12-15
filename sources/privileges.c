/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   privileges.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 19:53:41 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 04:08:49 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @brief Drops the effective ids to the real ids, and every capability. */
void    drop_privileges() {
    // printf("Original privileges: euid=%d, egid=%d\n", geteuid(), getegid());

    if (setgroups(0, NULL) != 0 && errno != EPERM)
        ping_error(EC_ERROR, errno, "setgroups");

    if (setgid(getgid()) != 0)
        ping_error(EC_ERROR, errno, "setgid");

    if (setuid(getuid()) != 0)
        ping_error(EC_ERROR, errno, "setuid");

    struct __user_cap_header_struct cap_header = { .version = _LINUX_CAPABILITY_VERSION_3, .pid = 0 };
    struct __user_cap_data_struct   cap_data[_LINUX_CAPABILITY_U32S_3] = {0};
    if (syscall(SYS_capset, &cap_header, cap_data) != 0)
        ping_error(EC_ERROR, errno, "capset");

    // printf("Privileges dropped to euid=%d, egid=%d\n", geteuid(), getegid());
}
