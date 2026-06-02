#!/usr/bin/env sh

# These tests do only test timers. It doesn't any form of proof of correctness of the output.

log() {
    echo "[$(date +'%Y-%m-%d %H:%M:%S')] $*";
}

make -C .. fclean && make -C .. optimize;

iptables_reject() {
    icmp4_error_type="$1";
    icmp6_error_type="$2";

    if [ -z "$icmp4_error_type" ] || [ -z "$icmp6_error_type" ]; then
        log "Error: missing arguments. Expected <icmp4_error_type> <icmp6_error_type>";
        exit 1;
    fi

    sudo /usr/sbin/iptables -A INPUT -p icmp --icmp-type echo-request -j REJECT --reject-with "$icmp4_error_type";
    sudo /usr/sbin/ip6tables -A INPUT -p icmpv6 --icmpv6-type echo-request -j REJECT --reject-with "$icmp6_error_type";
}

iptables_flush() {
    sudo /usr/sbin/iptables -F;
    sudo /usr/sbin/ip6tables -F;
}

ping_prohibited() {
    iptables_flush;
    iptables_reject "icmp-net-prohibited" "icmp6-adm-prohibited";
    ../ft_ping localhost --count 5
    iptables_flush;
}

ping_dest_unreachable() {
    iptables_flush;
    iptables_reject "icmp-host-unreachable" "icmp6-addr-unreachable";
    ../ft_ping localhost --count 5
    iptables_flush;
}

ping_ttl_exceeded() {
    iptables_flush;
    iptables_reject "icmp-net-unreachable" "icmp6-no-route";
    ../ft_ping localhost --count 5
    iptables_flush;
}

ping_prohibited;
ping_dest_unreachable;
ping_ttl_exceeded;
