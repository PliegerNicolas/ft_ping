/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   set_option.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/07 21:07:31 by nplieger          #+#    #+#             */
/*   Updated: 2026/04/09 22:10:11 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "internal/options.h"

/* * =============================== STATIC =============================== * */

static inline bool  should_use_next_arg_as_posarg(const picked_option_spec_t picked_opt_spec) {
    return picked_opt_spec.extracted_posarg.arg == NULL;
};

static inline bool  has_next_arg_been_consumed(const bool posarg_is_next_arg, const bool posarg_consumed) {
    return posarg_is_next_arg && posarg_consumed;
}

static picked_option_spec_t set_short_options_until_arg_required(const option_spec_t option_specs[], options_t *options, const parsed_opt_t parsed_option) {
    assert(parsed_option.type == OPT_SHORT);

    picked_option_spec_t    last_picked_option_spec = {0};

    for(int i = 0; parsed_option.extended_name[i]; ++i) {
        char  *extended_short_opt_name = parsed_option.extended_name + i;

        last_picked_option_spec = pick_short_option_spec(option_specs, extended_short_opt_name);
        if (!last_picked_option_spec.option_spec) {
            // We build a new `parsed_op_t` and ensure it it's short options str at the found invalid char.
            const parsed_opt_t  invalid_parsed_opt = { .extended_name = extended_short_opt_name, .type = OPT_SHORT };
            ping_error_options_unrecognized_argument(EC_USAGE, invalid_parsed_opt);
        }

        if (is_argument_expected(last_picked_option_spec.option_spec->posarg_req))
            break;

        const matched_opt_t matched_option = { .name = last_picked_option_spec.matched_option_name, .type = OPT_SHORT };
        const posarg_t  posarg = { .arg = NULL, .requirement = ARG_NONE };
        last_picked_option_spec.option_spec->set_option(options, matched_option, posarg);
    }
    
    return last_picked_option_spec;
}

/* * ============================== EXTERNAL ============================== * */

bool    set_options(const option_spec_t option_specs[], options_t *options, const parsed_opt_t parsed_option, const char *next_arg) {
    assert(option_specs && options);
    assert(parsed_option.extended_name && (parsed_option.type == OPT_SHORT || parsed_option.type == OPT_LONG));

    picked_option_spec_t    picked_opt_spec = {0};

    switch(parsed_option.type) {
        case OPT_SHORT:
            // picked_opt_spec = pick_short_option_spec(option_specs, parsed_option.extended_name);
            picked_opt_spec = set_short_options_until_arg_required(option_specs, options, parsed_option);
            break;
        case OPT_LONG:
            picked_opt_spec = pick_long_option_spec(option_specs, parsed_option.extended_name);
            break;
        default:
            ping_error(EC_ERROR, 0, "unknown 'parsed_opt_t.type' in switch-case statement: %d", parsed_option.type);
    }

    if (!picked_opt_spec.option_spec)
        ping_error_options_unrecognized_argument(EC_USAGE, parsed_option);

    const bool          posarg_is_next_arg = should_use_next_arg_as_posarg(picked_opt_spec);
    const char          *selected_posarg = posarg_is_next_arg ?  next_arg : picked_opt_spec.extracted_posarg.arg;

    const matched_opt_t matched_option = { .name = picked_opt_spec.matched_option_name, .type = picked_opt_spec.type };
    const posarg_t      posarg = { .arg = selected_posarg, .requirement = picked_opt_spec.extracted_posarg.requirement };
    
    const bool          consumed_posarg = picked_opt_spec.option_spec->set_option(options, matched_option, posarg);

    // printf("matched_option: %s (type: %d)\n", matched_option.name, matched_option.type);
    // printf("posarg: %s (req: %d)\n", posarg.arg, posarg.requirement);
    // printf("\n");

    return has_next_arg_been_consumed(posarg_is_next_arg, consumed_posarg);
}
