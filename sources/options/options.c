/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   options.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 20:34:37 by nplieger          #+#    #+#             */
/*   Updated: 2026/01/13 23:49:01 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/options.h"

/* * =============================== STATIC =============================== * */

static void set_host_operand_once(options_t *options, const char *arg) {
    if (!options->host_operand)
        options->host_operand = arg;
}

/* * ============================== EXTERNAL ============================== * */

options_t    parse_options(int argc, char *argv[]) {
    const option_spec_t *option_specs = get_options();
    options_t            options;

    set_default_options(&options);

    if (argc <= 1 || !option_specs)
        return options;

    bool    process_options = true;
    for (int i = 1; i < argc && argv[i]; ++i) {
        parsed_opt_t    parsed_option = parse_arg(argv[i]);
        const char      *next_arg = argv[i + 1];
        bool            next_arg_consumed = false;

        if (!process_options) {
            set_host_operand_once(&options, argv[i]);
            break;
        }

        switch (parsed_option.type) {
            case OPT_SHORT:
            case OPT_LONG:
                next_arg_consumed = set_options(option_specs, &options, parsed_option, next_arg);
                break;
            case OPT_END_OF_OPTIONS:
                process_options = false;
                break;
            case OPT_UNKNOWN:
            default:
                set_host_operand_once(&options, argv[i]);
                break;
        }

        if (next_arg_consumed)
            i += 1;
    }

    return options;
}
