# ft_ping

A reimplementation of the [inetutils-2.0 ping](https://manpages.debian.org/unstable/inetutils-ping/ping.1.en.html) command.  
Please try out the reference ping implementation using the provided [Dockerfile](./docker/inetutils-2.0/Dockerfile).

My implementation doesn't cover all the reference's capabilities but tries to match the implemented ones. Minor enhancements have been made where appropriate, provided they do not significantly alter the behavior of the original implementation.

To understand how the PING command works see the ICMP protocol specifications ([RFC.792](https://datatracker.ietf.org/doc/html/rfc792)).

## Flow Chart

1. **Parse command-line arguments** (`getopt()`style).
2. **Resolve provided `host_operand` and select first routable destination address.**. ICMP operates over IP, so only IPv4 (AF_INET) or IPv6 (AF_INET6) addresses are valid.
3. **Create and configure the source socket based on parsed options.** Use unprivileged ICMP `SOCK_DGRAM` or `SOCK_RAW` as fallback. `SOCK_RAW` might necessitate dedicated privileges (net_raw or sudo).
4. **Build the ICMP Echo Request message**. If not provided by the OS network stack, build the IP datagram using this ICMP message as its payload.
5. **Send the IP datagram to the target**.
6. **Process and display incoming replie(s) for a given (interval) time.** Goto step 5 if interval elapsed. Continue if any other halting condition occured.
7. **Wait for and process any late response for a given (linger) time.**
8. **Display final statistics**.
