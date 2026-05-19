/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clear.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/18 18:02:15 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/18 18:07:50 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note Clears everything but the `(request_t *)->ops` struct. */
void    clear_request(struct request_s *self) {
    ASSERT_REQUEST(self);

    typeof(self->ops)   saved_ops = self->ops;
    *self = (struct request_s){0};
    self->ops = saved_ops;

    ASSERT_UNINITIALIZED_REQUEST(self);
}
