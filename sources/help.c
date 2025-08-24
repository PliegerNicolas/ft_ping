/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   help.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 21:44:34 by nplieger          #+#    #+#             */
/*   Updated: 2025/08/25 00:34:25 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

static int calc_max_opt_width(const option_t *options)
{
    int max_opt_width = 0;

    for (size_t i = 0; options[i].short_opt || options[i].long_opt; ++i)
    {
        const option_t  *opt = &options[i];
        int             len = 0;

        if (opt->short_opt)
            len = 3;
        if (opt->long_opt)
            len = 5 + 2 + strlen(opt->long_opt);
        if (opt->arg)
            len += 1 + strlen(opt->arg);
        max_opt_width = MAX(max_opt_width, len);
    };

    return max_opt_width;
}

void    put_help()
{
    const option_t  *options = get_options();
    const int       max_opt_width = calc_max_opt_width(options);

    printf("Usage: ping [OPTION...] HOST ...\n");
    printf("Send ICMP ECHO_REQUEST packets to network hosts.\n");

    printf("\nNotice:\n\n");

    printf(" - This ping implementation is largely inspired by Inetutils 2.0.\n");
    printf(" - It only handles ICMP_ECHO packets.\n");

    printf("\nOptions:\n\n");
    
    for (size_t i = 0; options[i].short_opt || options[i].long_opt; ++i)
    {
        const option_t  *opt = &options[i];
        char            optbuf[128] = {0};
        int             n = 0;

        if (opt->short_opt)
            n += snprintf(optbuf + n, sizeof(optbuf) - n, "-%c", opt->short_opt);
        if (opt->long_opt)
            n += snprintf(optbuf + n, sizeof(optbuf) - n, "%s--%s", opt->short_opt ? ", " : "    ", opt->long_opt);
        if (opt->arg)
            n += snprintf(optbuf + n, sizeof(optbuf) - n, "=%s", opt->arg);
        printf(" %-*s  %s\n", max_opt_width, optbuf, opt->desc);
    };
}
