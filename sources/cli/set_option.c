/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   set_option.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 21:07:31 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/08 03:09:23 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ping.h"

/* * =============================== STATIC =============================== * */

static inline bool  should_use_next_arg_as_posarg(const picked_option_spec_t picked_opt_spec) {
    return picked_opt_spec.extracted_posarg.arg == NULL;
};

static inline bool  has_next_arg_been_consumed(const bool posarg_is_next_arg, const bool posarg_consumed) {
    return posarg_is_next_arg && posarg_consumed;
}

static picked_option_spec_t set_short_options_until_arg_required(const option_spec_t option_specs[], config_t *config, const parsed_opt_t parsed_option) {
    assert(parsed_option.type == OPT_SHORT);

    picked_option_spec_t    last_picked_option_spec = {0};

    for(int i = 0; parsed_option.extended_name[i]; ++i) {
        char  *extended_short_opt_name = parsed_option.extended_name + i;

        last_picked_option_spec = pick_short_option_spec(option_specs, extended_short_opt_name);
        if (!last_picked_option_spec.option_spec) {
            print_unrecognized_argument((parsed_opt_t){ .extended_name = extended_short_opt_name, .type = OPT_SHORT });
            exit(EX_USAGE);
        }

        if (is_argument_expected(last_picked_option_spec.option_spec->posarg_req))
            break;

        const matched_opt_t matched_option = { .name = last_picked_option_spec.matched_option_name, .type = OPT_SHORT };
        const posarg_t  posarg = { .arg = NULL, .requirement = ARG_NONE };
        last_picked_option_spec.option_spec->set_option(config, matched_option, posarg);
    }
    
    return last_picked_option_spec;
}

/* * ============================== EXTERNAL ============================== * */

bool    set_options(const option_spec_t option_specs[], config_t *config, const parsed_opt_t parsed_option, const char *next_arg) {
    assert(option_specs != NULL);
    assert(config != NULL);
    assert(parsed_option.extended_name != NULL && (parsed_option.type == OPT_SHORT || parsed_option.type == OPT_LONG));

    picked_option_spec_t    picked_opt_spec = {0};

    switch(parsed_option.type) {
        case OPT_SHORT:
            // picked_opt_spec = pick_short_option_spec(option_specs, parsed_option.extended_name);
            picked_opt_spec = set_short_options_until_arg_required(option_specs, config, parsed_option);
            break;
        case OPT_LONG:
            picked_opt_spec = pick_long_option_spec(option_specs, parsed_option.extended_name);
            break;
        default:
            fprintf(stderr, "internal error: invalid option.type value in switch case statement: %d\n", parsed_option.type);
            exit(EXIT_FAILURE);
            break;
    }

    
    if (!picked_opt_spec.option_spec) {
        print_unrecognized_argument(parsed_option);
        exit(EX_USAGE);
    }

    const bool          posarg_is_next_arg = should_use_next_arg_as_posarg(picked_opt_spec);
    const char          *selected_posarg = posarg_is_next_arg ?  next_arg : picked_opt_spec.extracted_posarg.arg;

    const matched_opt_t matched_option = { .name = picked_opt_spec.matched_option_name, .type = picked_opt_spec.type };
    const posarg_t      posarg = { .arg = selected_posarg, .requirement = picked_opt_spec.extracted_posarg.requirement };
    
    const bool          consumed_posarg = picked_opt_spec.option_spec->set_option(config, matched_option, posarg);

    // printf("matched_option: %s (type: %d)\n", matched_option.name, matched_option.type);
    // printf("posarg: %s (req: %d)\n", posarg.arg, posarg.requirement);
    // printf("\n");

    return has_next_arg_been_consumed(posarg_is_next_arg, consumed_posarg);
}
