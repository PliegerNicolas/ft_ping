/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   icmp.h                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/14 00:59:10 by nplieger          #+#    #+#             */
/*   Updated: 2025/10/14 03:19:16 by nplieger         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef ICMP_H
# define ICMP_H

/* *************************************************************************** */
/* *                                 INCLUDES                                * */
/* *************************************************************************** */

/* libc */
# include <stdbool.h> // FOR: bool
# include <stddef.h> // FOR: size_t
# include <stdint.h> // FOR: uint8_t, uint32_t ...
# include <assert.h> // FOR: assert()
# include <string.h> // FOR: memcpy()
# include <errno.h> // FOR errno

# include <sys/types.h> // FOR: 
# include <sys/socket.h> // FOR: AF_INET, SOCK_RAW...
# include <netdb.h> // FOR: struct addrinfo, getaddrinfo...
# include <netinet/ip_icmp.h> // FOR: icmphdr

/* Non libc */

/* Annexe headers */

/* *************************************************************************** */
/* *                                  MACROS                                 * */
/* *************************************************************************** */

/* *************************************************************************** */
/* *                                  MODELS                                 * */
/* *************************************************************************** */

/* * ========================= FORWARD DECLARATIONS ======================== * */

/* * ================================ ENUMS ================================ * */

/* * =============================== STRUCTS =============================== * */

/**
 * @brief Holds information about the network target of our ping command
 * and how it's accessed.
*/
typedef struct target_s {
    struct {
        int fd;
        int family;
        int socktype;
        int protocol;
    } socket;
    struct {
        struct sockaddr_storage addr;
        socklen_t               addrlen;
    } addrinfo;
    int err_code;
} target_t;

/* *************************************************************************** */
/* *                                PROTOTYPES                               * */
/* *************************************************************************** */

// target.c

target_t    resolve_icmp_target(const char *host_operand, const uint32_t runtime_flags);

// payload.c

// configure.c

int         configure_ai_family(const uint32_t runtime_flags);
int         configure_ai_flags(const uint32_t runtime_flags);

#endif // ICMP_H