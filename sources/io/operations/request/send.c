/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   send.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/17 16:35:33 by nplieger          #+#    #+#             */
/*   Updated: 2026/12/15 02:42:08 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "root.h"

/* * =============================== STATIC =============================== * */

static ssize_t  send_to_dest(const struct request_s *self, const pingio_t *pio) {
    // If already connected `sendto()` would skip the kernel's resolution of `::` to `::1`.
    if (pio->ops.uses_icmp_unprivileged_dgram_socket(pio))
        return send(pio->socket->fd, self->buffer, self->icmp_msg_length, 0);

    const struct sockaddr   *dest = (const struct sockaddr *)&pio->dest.addr->sockaddr;
    return sendto(pio->socket->fd, self->buffer, self->icmp_msg_length, 0, dest, pio->dest.addr->sockaddr_len);
}

/* * ============================== EXTERNAL ============================== * */

bool    send_request(const struct request_s *self, pingctx_t *pctx, const pingio_t *pio) {
    ASSERT_REQUEST(self);
    ASSERT_PCTX(pctx);
    ASSERT_PIO(pio);

    ssize_t sent_bytes = send_to_dest(self, pio);
    int     send_errno = errno;

    // A pending ICMP error (about a previous request) makes send() fail without sending anything.
    // We drain the error queue, then resend the request.
    if (sent_bytes < 0 && receive_icmp_error_queue(pctx, pio) > 0) {
        sent_bytes = send_to_dest(self, pio);
        send_errno = errno;
    }

    if (sent_bytes < 0 || (size_t)sent_bytes != self->icmp_msg_length)
        return ping_error(0, send_errno, "sendto failed"), false;

    pctx->ops.upsert_pacing_interval_timer(pctx);
    pctx->state.probes.sent += 1;

    put_ping_request(pctx);
    return true;
}
