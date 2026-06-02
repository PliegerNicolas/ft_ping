#!/usr/bin/env sh

# These tests do only test timers. It doesn't any form of proof of correctness of the output.

make fclean && make optimize;

FT_PING="sudo ./ft_ping";
INETUTILS_PING="docker exec -i inetutils-2.0 ping";
TOLERANCE=0.5; # In seconds.

reject_icmp_requests() {
    icmp_error_type="$1";
    sudo /usr/sbin/iptables -A INPUT -p icmp --icmp-type echo-request -j REJECT --reject-with $icmp_error_type
    sudo /usr/sbin/ip6tables -A INPUT -p icmpv6 --icmpv6-type echo-request -j REJECT --reject-with $icmp_error_type
}

restore() {
    icmp_error_type="$1";
    sudo /usr/sbin/iptables -D INPUT -p icmp --icmp-type echo-request -j REJECT --reject-with $icmp_error_type
    sudo /usr/sbin/ip6tables -D INPUT -p icmpv6 --icmpv6-type echo-request -j REJECT --reject-with $icmp_error_type
}

reject_icmp_requests;
$FT_PING localhost --count 5
restore;
