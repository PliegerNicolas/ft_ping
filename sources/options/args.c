/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   args.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:34:37 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/25 06:11:16 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_options.h"

/* * =============================== STATIC =============================== * */

static void set_host_operand_once(config_t *config, const char *arg) {
    if (!config->host_operand)
        config->host_operand = arg;
}

/* * ============================== EXTERNAL ============================== * */

config_t    parse_args(int argc, char *argv[]) {
    const option_spec_t *option_specs = get_options();
    config_t            config;

    assert(option_specs);
    init_default_config(&config);

    if (argc <= 1)
        return config;

    bool    process_options = true;
    for (int i = 1; i < argc && argv[i]; ++i) {
        parsed_opt_t    parsed_option = parse_option(argv[i]);
        const char      *next_arg = argv[i + 1];
        bool            next_arg_consumed = false;

        if (!process_options) {
            set_host_operand_once(&config, argv[i]);
            break;
        }

        switch (parsed_option.type) {
            case OPT_SHORT:
            case OPT_LONG:
                next_arg_consumed = set_options(option_specs, &config, parsed_option, next_arg);
                break;
            case OPT_END_OF_OPTIONS:
                process_options = false;
                break;
            case OPT_UNKNOWN:
            default:
                set_host_operand_once(&config, argv[i]);
                break;
        }

        if (next_arg_consumed)
            i += 1;
    }

    return config;
}
