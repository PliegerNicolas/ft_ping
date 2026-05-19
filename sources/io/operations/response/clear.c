/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clear.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:19:53 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/18 10:21:41 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note Clears everything but the `(response_t *)->ops` struct. */
void    clear_response(struct response_s *self) {
    ASSERT_RESPONSE(self);

    typeof(self->ops)   saved_ops = self->ops;
    *self = (struct response_s){0};
    self->ops = saved_ops;

    ASSERT_UNINITIALIZED_RESPONSE(self);
}
