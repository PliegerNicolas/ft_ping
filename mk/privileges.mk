# Usage: include mk/privileges.mk

#* *************************************************************************** *#
#* *                               REQUIREMENTS                              * *#
#* *************************************************************************** *#

privileges.required_variables := RESET GREEN ORANGE GRAY

$(foreach variable,$(privileges.required_variables),$(if $(strip $($(variable))),,$(error $(variable) is undefined or empty)))

#* *************************************************************************** *#
#* *                                 SETTINGS                                * *#
#* *************************************************************************** *#

# To run, ping needs one of:
# - Raw ICMP socket capabilities (cf. CAP_NET_RAW).
# - Unprivileged ICMP datagram sockets (IPv4 whitelist: /proc/sys/net/ipv4/ping_group_range).
# Here are some used strategies from least to most dangerous:
# 1. [iputils] Set CAP_NET_RAW capabilities on the executable file: 'setcap cap_net_raw+ep <executable>'.
# 2. [inetutils] Set the 'setuid' flag as root on the executable file: 'chown root:root <executable>' and 'chmod u+s <executable>'.
# 3. Run the program as root (su, sudo...).
# 4. Rely on unprivileged ICMP datagram sockets.

# Usage: make USE_CAPNET_RAW=0 USE_SETUID=1
USE_CAPNET_RAW      ?= 1
USE_SETUID          ?= 0

#* *************************************************************************** *#
#* *                                 HELPERS                                 * *#
#* *************************************************************************** *#

define privileges.set_net_raw_capabilities
    if ! command -v setcap >/dev/null 2>&1; then \
        printf '%s\n' "❌ $(ORANGE)Binary 'setcap' not found: $(GRAY)failed to set CAP_NET_RAW capabilities on '$(1)'.$(RESET)"; \
    elif setcap cap_net_raw+ep $(1) 2>/dev/null; then \
        printf '%s\n' "✅ $(GREEN)Successfully set CAP_NET_RAW capabilities on '$(1)'.$(RESET)"; \
    else \
        printf '%s\n' "❌ $(ORANGE)Not enough permissions: $(GRAY)failed to set CAP_NET_RAW capabilities on '$(1)'.$(RESET)"; \
    fi
endef

define privileges.set_setuid_flag
    if chown root:root $(1) 2>/dev/null && chmod u+s $(1) 2>/dev/null; then \
        printf '%s\n' "✅ $(GREEN)Successfully set SetUID flag on '$(1)'.$(RESET)"; \
    else \
        printf '%s\n' "❌ $(ORANGE)Not enough permissions: $(GRAY)failed to set SetUID flag on '$(1)'.$(RESET)"; \
    fi
endef

define privileges.none
    printf '%s\n' "📍 $(ORANGE)No privileges set: $(GRAY)run '$(1)' as root or with appropriate capabilities.$(RESET)"
endef

#* *************************************************************************** *#
#* *                                 ACTIONS                                 * *#
#* *************************************************************************** *#

define privileges.set
    if [ "$(USE_CAPNET_RAW)" -ne 0 ]; then \
        $(call privileges.set_net_raw_capabilities,$(1)); \
    elif [ "$(USE_SETUID)" -ne 0 ]; then \
        $(call privileges.set_setuid_flag,$(1)); \
    else \
        $(call privileges.none,$(1)); \
    fi
endef
