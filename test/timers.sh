#!/usr/bin/env sh

# These tests do only test timers. It doesn't any form of proof of correctness of the output.

log() {
    echo "[$(date +'%Y-%m-%d %H:%M:%S')] $*";
}

make -C .. fclean && make -C .. optimize;
docker compose -f ../docker/compose.yml up -d --build;

FT_PING="sudo ../ft_ping";
INETUTILS_PING="docker exec -i inetutils-2.0 ping";
TOLERANCE=0.5; # In seconds.

run_test() {
    _host="${1:-localhost}";
    _args="${2:-}";
    _threshold=0.5;
    _color_red="\033[1;31m";
    _color_green="\033[1;32m";
    _color_cyan="\033[1;36m";
    _color_light_gray="\033[0;37m";
    _color_reset="\033[0m";

    echo "================================";
    echo "ping $_host $_args";
    echo "================================";

    echo "$_color_cyan[ft_ping]$_color_reset";
    ft_output=$(time -p $FT_PING $_host $_args 2>&1);
    ft_ping_output=$(printf "%s" "${ft_output%real*}")
    ft_ping_time_stats="${ft_output#$ft_ping_output}";
    ft_ping_real_time=$(echo "$ft_ping_time_stats" | awk '/real/ {print $2}');
    echo "$ft_ping_output\n";
    echo "${_color_light_gray}Real time:${_color_reset} ${ft_ping_real_time}s\n";
    
    echo "$_color_cyan[inetutils-2.0]$_color_reset";
    iu_output=$(time -p $INETUTILS_PING $_host $_args 2>&1);
    iu_ping_output=$(printf "%s" "${iu_output%real*}")
    iu_ping_time_stats="${iu_output#$iu_ping_output}";
    iu_ping_real_time=$(echo "$iu_ping_time_stats" | awk '/real/ {print $2}');
    echo "$iu_ping_output\n";
    echo "${_color_light_gray}Real time:${_color_reset} ${iu_ping_real_time}s\n";

    delta_real_time=$(echo "diff = $ft_ping_real_time - $iu_ping_real_time; if (diff < 0) diff * -1 else diff" | bc -l);

    if [ "$(echo "$delta_real_time < $_threshold" | bc -l)" -eq 1 ]; then
        echo "$_color_green[PASS]$_color_reset ft_ping's timing is within $_threshold seconds of inetutils-2.0.";
    else
        echo "$_color_red[FAIL]$_color_reset ft_ping's timing differs from inetutils-2.0 by more than $_threshold seconds.";
    fi

    echo ""
}

# Count
# run_test "localhost" "--count 1";
# run_test "localhost" "--count 3";
# run_test "192.0.2.1" "--count 1";
# run_test "192.0.2.1" "--count 3";

# Timeout
# run_test "localhost" "--timeout 1";
# run_test "localhost" "--timeout 5";
# run_test "192.0.2.1" "--timeout 1";
# run_test "192.0.2.1" "--timeout 5";

# Count + Timeout
run_test "localhost" "--count 3 --timeout 1"; # Weard
run_test "localhost" "--count 3 --timeout 5";
run_test "192.0.2.1" "--count 3 --timeout 1";
run_test "192.0.2.1" "--count 3 --timeout 5";

# Interval + Timeout
run_test "localhost" "--interval 0.5 --timeout 1";
run_test "localhost" "--interval 1 --timeout 5"; # Weard
run_test "192.0.2.1" "--interval 0.5 --timeout 1";
run_test "192.0.2.1" "--interval 1 --timeout 5";

# Count + Interval
run_test "localhost" "--count 3 --interval 0.5"; # Weard
run_test "localhost" "--count 3 --interval 1"; # Really weard
run_test "192.0.2.1" "--count 3 --interval 0.5";
run_test "192.0.2.1" "--count 3 --interval 1";

# Size
# run_test "localhost" "--size 32 --count 5";
# run_test "localhost" "--size 64 --count 5";
# run_test "192.0.2.1" "--size 32 --count 5";
# run_test "192.0.2.1" "--size 64 --count 5";

# Flood
# run_test "localhost" "--flood --count 100";
# run_test "192.0.2.1" "--flood --count 100";
