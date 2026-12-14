/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   send.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:35:33 by nplieger          #+#    #+#             */
/*   Updated: 2026/06/30 12:28:28 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

bool    send_request(const struct request_s *self, pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_REQUEST(self);
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    // const ssize_t   sent_bytes = sendto(pio->socket->fd, self->buffer, self->icmp_msg_length, 0, (struct sockaddr*)&pio->dest.addr->sockaddr, pio->dest.addr->sockaddr_len);
    const ssize_t   sent_bytes = send(pio->socket->fd, self->buffer, self->icmp_msg_length, 0);
    if (sent_bytes < 0 || (size_t)sent_bytes != self->icmp_msg_length)
        return ping_error(0, errno, "sendto failed"), false;

    pctx->ops.upsert_pacing_interval_timer(pctx);
    pctx->state.probes.sent += 1;

    put_ping_request(pctx);
    return true;
}
