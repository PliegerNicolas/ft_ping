/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   send.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:35:33 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 01:24:02 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

/* * ============================== EXTERNAL ============================== * */

bool    send_request(const struct request_s *self, pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_REQUEST(self);
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    ssize_t sent_bytes = send(pio->socket->fd, self->buffer, self->icmp_msg_length, 0);
    int     send_errno = errno;

    // A pending ICMP error (about a previous request) makes send() fail without sending anything.
    // We drain the error queue, then resend the request.
    if (sent_bytes < 0 && receive_icmp_error_queue(pctx, pio) > 0) {
        sent_bytes = send(pio->socket->fd, self->buffer, self->icmp_msg_length, 0);
        send_errno = errno;
    }

    if (sent_bytes < 0 || (size_t)sent_bytes != self->icmp_msg_length)
        return ping_error(0, send_errno, "sendto failed"), false;

    pctx->ops.upsert_pacing_interval_timer(pctx);
    pctx->state.probes.sent += 1;

    put_ping_request(pctx);
    return true;
}
