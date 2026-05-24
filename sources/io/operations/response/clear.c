/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clear.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:19:53 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/19 19:47:47 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note Clears everything but the `(response_t *)->ops` struct. */
void    clear_response(struct response_s *self) {
    assert(self);

    typeof(self->ops)   saved_ops = self->ops;
    *self = (struct response_s){0};
    self->ops = saved_ops;

    ASSERT_UNINITIALIZED_RESPONSE(self);
}
