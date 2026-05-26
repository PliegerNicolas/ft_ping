/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ping_io.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 02:27:46 by nplieger          #+#    #+#             */
/*   Updated: 2026/05/26 23:35:06 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ping_io.h"

/* * =============================== STATIC =============================== * */

static bool is_response_marked_as_received(const struct pingio_s *self, const resp_t *resp) {
    ASSERT_PIO(self);
    ASSERT_RESPONSE(resp);

    if (!resp->ops.has_echo_reply_type(resp))
        return false;
    const uint16_t  seqnum = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length).seqnum;
    return RCVD_BITMAP_BIT_ISSET(self->rcvd_bitmap, seqnum);
}

static void mark_response_as_received(struct pingio_s *self, const resp_t *resp) {
    ASSERT_PIO(self);
    ASSERT_RESPONSE(resp);

    if (!resp->ops.has_echo_reply_type(resp))
        return;
    const uint16_t  seqnum = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length).seqnum;
    RCVD_BITMAP_BIT_SET(self->rcvd_bitmap, seqnum);
}

static void init_ping_io(struct pingio_s *self, const sock_t *socket, const netaddr_t *dest_addr, const char *input_host) {
    ASSERT_BASE_PIO(self);

    // Socket
    self->socket = socket;

    // Pollset
    self->pollset = (struct pollfd) {
        .fd = socket->fd,
        .events = POLLIN,
        .revents = 0,
    };

    // Iovec
    self->iovec[0].iov_base = self->recv_buffer;
    self->iovec[0].iov_len = self->recv_buffer_length;

    // Msghdr: iovec
    self->msghdr.msg_iov = self->iovec;
    self->msghdr.msg_iovlen = sizeof(self->iovec) / sizeof(*self->iovec);
    // Msghdr: ctrl buffer (ancillary data).
    self->msghdr.msg_control = self->ctrl_buffer;
    self->msghdr.msg_controllen = sizeof(self->ctrl_buffer);

    // Destination
    self->dest.addr = dest_addr;
    self->dest.input_host = input_host;
    resolve_ip(self->socket->ai_family, &self->dest.addr->sockaddr, self->dest.ip, sizeof(self->dest.ip));
    // resolve_fqdn(&self->dest.addr->sockaddr, self->dest.addr->sockaddr_len, self->dest.fqdn, sizeof(self->dest.fqdn)); // Causes still reachable leak.

    ASSERT_PIO(self);
}

/* * ============================== EXTERNAL ============================== * */

pingio_t    new_ping_io() {

    pingio_t    pio = {0};

    pio.ops.init = init_ping_io;
    pio.ops.mark_received = mark_response_as_received;
    pio.ops.already_received = is_response_marked_as_received;

    const size_t    recv_buffer_size = IP_MAX_PACKET_SIZE;
    pio.recv_buffer = malloc(recv_buffer_size * sizeof(*pio.recv_buffer));
    if (!pio.recv_buffer)
        return (errno = ENOMEM), (pingio_t){0};
    pio.recv_buffer_length = recv_buffer_size;

    // TODO malloc it.
    (void)pio.ctrl_buffer;
    pio.ctrl_buffer_length = sizeof(pio.ctrl_buffer);

    return pio;
}

void    del_ping_io(pingio_t *pio) {
    ASSERT_PIO(pio);

    if (pio->recv_buffer)
        free(pio->recv_buffer);
    pio->recv_buffer = NULL;
    pio->recv_buffer_length = 0;

    memset(pio, 0, sizeof(*pio));
}