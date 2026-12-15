/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clear.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/18 18:02:15 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 21:33:02 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

/** @note Restores the request to the state specified in `ASSERT_BASE_REQUEST`. */
void    clear_request(struct request_s *self) {
    ASSERT_BASE_REQUEST(self);

    typeof(self->buffer)            saved_buffer = self->buffer;
    typeof(self->buffer_length)     saved_buffer_length = self->buffer_length;
    typeof(self->ops)               saved_ops = self->ops;

    memset(self, 0, sizeof(*self));

    self->buffer = saved_buffer;
    self->buffer_length = saved_buffer_length;
    self->ops = saved_ops;

    ASSERT_BASE_REQUEST(self);
}
