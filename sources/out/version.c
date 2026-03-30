/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   version.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/11 20:39:21 by nplieger          #+#    #+#             */
/*   Updated: 2026/03/08 17:22:48 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

static const char *version_str =
    "ft_ping(42) 1.0.0\n"
    "\n"
    "This project was developed as part of a school subject.\n"
    "It is intended for study purposes and may contain errors or bad practices.\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND.\n"
    "\n"
    "Written by Nicolas Plieger.\n";

void    put_version() {
    printf("%s", version_str);
}