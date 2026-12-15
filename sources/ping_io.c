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

#include "internal/io.h"

/* * =============================== STATIC =============================== * */

static bool is_response_marked_as_received(const struct pingio_s *self, const resp_t *resp) {
    ASSERT_PIO(self);
    ASSERT_RESPONSE(resp);

    if (!resp->ops.has_echo_reply_type(resp))
        return false;
    const uint16_t  seqnum = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length).seqnum;
    return RCVD_BITMAP_BIT_ISSET(self->rcvd_bitmap, self->rcvd_bitmap_length, seqnum);
}

static void mark_response_as_received(struct pingio_s *self, const resp_t *resp) {
    ASSERT_PIO(self);
    ASSERT_RESPONSE(resp);

    if (!resp->ops.has_echo_reply_type(resp))
        return;
    const uint16_t  seqnum = resp->ops.parse_icmphdr(resp->map.icmp.header, resp->icmp_message_length).seqnum;
    RCVD_BITMAP_BIT_SET(self->rcvd_bitmap, self->rcvd_bitmap_length, seqnum);
}

static bool uses_icmpV4_unprivileged_dgram_socket(const struct pingio_s *self) {
    ASSERT_PIO(self);

    return self->socket && self->socket->fd >= 0
        && self->socket->ai_socktype == SOCK_DGRAM
        && self->socket->ai_protocol == IPPROTO_ICMP;
}

static bool uses_icmpV6_unprivileged_dgram_socket(const struct pingio_s *self) {
    ASSERT_PIO(self);

    return self->socket && self->socket->fd >= 0
        && self->socket->ai_socktype == SOCK_DGRAM
        && self->socket->ai_protocol == IPPROTO_ICMPV6;
}

static bool uses_icmpV4_raw_socket(const struct pingio_s *self) {
    ASSERT_PIO(self);

    return self->socket && self->socket->fd >= 0
        && self->socket->ai_socktype == SOCK_RAW
        && self->socket->ai_protocol == IPPROTO_ICMP;
}

static bool uses_icmpV6_raw_socket(const struct pingio_s *self) {
    ASSERT_PIO(self);

    return self->socket && self->socket->fd >= 0
        && self->socket->ai_socktype == SOCK_RAW
        && self->socket->ai_protocol == IPPROTO_ICMPV6;
}

static void init_ping_io(struct pingio_s *self, const sock_t *socket, const netaddr_t *dest_addr, const char *input_host, const bool numeric) {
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
    self->msghdr.msg_iovlen = 1;
    // Msghdr: ctrl buffer (ancillary data).
    self->msghdr.msg_control = self->ctrl_buffer;
    self->msghdr.msg_controllen = self->ctrl_buffer_length;

    // Destination
    self->dest.addr = dest_addr;
    self->dest.input_host = input_host;
    resolve_ip(self->socket->ai_family, &self->dest.addr->sockaddr, self->dest.ip, sizeof(self->dest.ip));
    if (!numeric)
        resolve_fqdn(&self->dest.addr->sockaddr, self->dest.addr->sockaddr_len, self->dest.fqdn, sizeof(self->dest.fqdn)); // Can Cause still reachable leak.

    ASSERT_PIO(self);
}

static bool map_ping_io_ops(const sock_t *socket, pingio_t *pio) {
    ASSERT_SOCKET(socket);
    assert(pio);

    pio->ops.init = init_ping_io;
    pio->ops.mark_received = mark_response_as_received;
    pio->ops.already_received = is_response_marked_as_received;
    
    switch(socket->ai_family) {
        case AF_INET:
            pio->ops.uses_icmp_raw_socket = uses_icmpV4_raw_socket;
            pio->ops.uses_icmp_unprivileged_dgram_socket = uses_icmpV4_unprivileged_dgram_socket;
            return true;
        case AF_INET6:
            pio->ops.uses_icmp_raw_socket = uses_icmpV6_raw_socket;
            pio->ops.uses_icmp_unprivileged_dgram_socket = uses_icmpV6_unprivileged_dgram_socket;
            return true;
        default:
            assert(0 && "Unexpected socket ai_family.");
            errno = EAFNOSUPPORT;
            return false;
    }
}

/* * ============================== EXTERNAL ============================== * */

pingio_t    *del_ping_io(pingio_t *pio) {
    assert(pio);

    if (pio->recv_buffer)
        free(pio->recv_buffer);
    pio->recv_buffer = NULL;
    pio->recv_buffer_length = 0;

    if (pio->ctrl_buffer)
        free(pio->ctrl_buffer);
    pio->ctrl_buffer = NULL;
    pio->ctrl_buffer_length = 0;

    if (pio->rcvd_bitmap)
        free(pio->rcvd_bitmap);
    pio->rcvd_bitmap = NULL;
    pio->rcvd_bitmap_length = 0;

    memset(pio, 0, sizeof(*pio));
    return pio;
}

pingio_t    new_ping_io(const sock_t *socket) {
    ASSERT_SOCKET(socket);

    pingio_t    pio = {0};

    if (!map_ping_io_ops(socket, &pio))
        return *del_ping_io(&pio);

    const size_t    recv_buffer_size = IP_MAX_PACKET_SIZE;
    pio.recv_buffer = malloc(recv_buffer_size * sizeof(*pio.recv_buffer));
    if (!pio.recv_buffer)
        return (errno = ENOMEM), *del_ping_io(&pio);
    pio.recv_buffer_length = recv_buffer_size;

    const size_t    ctrl_buffer_size = ICMP_MSG_CONTROL_SIZE;
    pio.ctrl_buffer = malloc(ctrl_buffer_size * sizeof(*pio.ctrl_buffer));
    if (!pio.ctrl_buffer)
        return (errno = ENOMEM), *del_ping_io(&pio);
    pio.ctrl_buffer_length = ctrl_buffer_size;

    const size_t    rcvd_bitmap_size = RCVD_BITMAP_SIZE;
    pio.rcvd_bitmap = malloc(rcvd_bitmap_size * sizeof(*pio.rcvd_bitmap));
    if (!pio.rcvd_bitmap)
        return (errno = ENOMEM), *del_ping_io(&pio);
    pio.rcvd_bitmap_length = rcvd_bitmap_size;
    memset(pio.rcvd_bitmap, 0, rcvd_bitmap_size * sizeof(*pio.rcvd_bitmap));

    return pio;
}
