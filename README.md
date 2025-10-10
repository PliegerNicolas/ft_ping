# ft_ping

A reimplementation of the [inetutils-2.0 ping](https://manpages.debian.org/unstable/inetutils-ping/ping.1.en.html) command.  
Please try out the reference ping implementation using the provided [Dockerfile](./docker/inetutils-2.0/Dockerfile).

My implementation doesn't cover all the reference's capabilities but tries to match the implemented ones. Minor enhancements have been made where appropriate, provided they do not significantly alter the behavior of the original implementation.

To understand how the PING command works see the ICMP protocol specifications ([RFC.792](https://datatracker.ietf.org/doc/html/rfc792)).

## Flow Chart

1. **Parse command-line arguments** (`getopt()`style).
2. **Resolve provided `host_operand` and select best matching destination address.**. ICMP operates over IP, so only IPv4 (AF_INET) or IPv6 (AF_INET6) addresses are valid.
3. **Create and configure the source socket based on parsed options.** Use `SOCK_RAW` for full control, or `SOCK_DGRAM` as a fallback for unprivileged operation.
4. **Build the ICMP Echo Request message**. If not provided by the OS network stack, build the IP datagram using this ICMP message as its payload.
5. **Send the IP datagram to the target**.
6. **Wait for a reply or any other halting condition.**
7. **Compute the round-trip time (RTT) and display the result**.
8. **Repeat until the end condition is met or a SIGINT is received (Ctrl+C)**.
