# ft_ping

## Implementation

A reimplementation of the [inetutils-2.0 ping](https://manpages.debian.org/unstable/inetutils-ping/ping.1.en.html) command.  
Please try out the reference ping implementation using the provided [Dockerfile](./docker/inetutils-2.0/Dockerfile).  

Minor enhancements have been added where appropriate, provided they do not significantly alter the behavior relative to the reference.
The enhancements coïncidently ressemble [iputils ping](https://packages.debian.org/fr/sid/iputils-ping) features.

You should know that in my implementation:
- Support for the `--ip-timestamp` option is incomplete.
- ICMP error reporting is incomplete: it handles raw ICMP errors, but not those retrieved via `ERR_MSGQUEUE`.

## References

To better understand my PING implementation, please refer to the following links:
- IPv4 [RFC.791](https://datatracker.ietf.org/doc/html/rfc791)
- IPv6 [RFC.8200](https://datatracker.ietf.org/doc/html/rfc8200)
- ICMP4 [RFC.792](https://datatracker.ietf.org/doc/html/rfc792)
- ICMP6 [RFC.4443](https://datatracker.ietf.org/doc/html/rfc4443)

Here is the general schema of the IP packet we send. Please refer to the provided RFCs to understand the content of each part of it.

![IP packet general model](./assets/ippacket.svg)