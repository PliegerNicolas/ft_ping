/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clear.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:19:53 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 21:33:41 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note Restores the response to the state specified in `ASSERT_BASE_RESPONSE`. */
void    clear_response(struct response_s *self) {
    ASSERT_BASE_RESPONSE(self);

    typeof(self->ops)   saved_ops = self->ops;

    memset(self, 0, sizeof(*self));

    self->ops = saved_ops;

    ASSERT_BASE_RESPONSE(self);
}
