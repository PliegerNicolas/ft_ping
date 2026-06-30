# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: nplieger <nplieger@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/06/01 10:36:26 by nplieger          #+#    #+#              #
#    Updated: 2026/06/30 12:16:32 by nplieger         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

#* *************************************************************************** *#
#* *                                    ID                                   * *#
#* *************************************************************************** *#

NAME				:=	ft_ping

# Compilation flags and utils.
CC					:=	gcc
CFLAGS				:=	-Wall -Wextra -Werror -DDEBUG

# Linkage
LD_FLAGS			:= -lm

# Artefact
ARTEFACT_NAME		:=	$(NAME)

#* *************************************************************************** *#
#* *                             RULE FILTERS                                * *#
#* *************************************************************************** *#

ifeq (debug, $(filter debug, $(MAKECMDGOALS)))
	CFLAGS				+=	-g3
endif

ifeq (optimize, $(filter optimize, $(MAKECMDGOALS)))
	CFLAGS				+=	-O3 -DNDEBUG
endif

ifeq (sanitize, $(filter sanitize, $(MAKECMDGOALS)))
	CFLAGS				+=	-g3 -fsanitize=address -fsanitize=leak -fsanitize=undefined
endif

#* *************************************************************************** *#
#* *                                  FILES                                  * *#
#* *************************************************************************** *#

#* Config *#

# Directories
SOURCES_DIR_PATH	:=	sources
HEADERS_DIR_PATHS	:=	includes includes/internal
OBJECTS_DIR_PATH	:=	objects

# File extensions
SOURCES_FILE_EXTENSION			:=	.c
HEADERS_FILE_EXTENSION			:=	.h

# Files
SOURCES_FILE_NAMES	:=	main \
						ping \
						ping_address \
						ping_loop \
						ping_context \
						ping_io \
						signal \
						privileges \
						io/socket \
						io/ip \
						io/icmp \
						io/ancillary_data \
						io/operations/request \
						io/operations/request/clear \
						io/operations/request/init \
						io/operations/request/upsert \
						io/operations/request/send \
						io/operations/response \
						io/operations/response/process \
						io/operations/response/is_well_formed \
						io/operations/response/is_solicited \
						io/operations/response/has_echo_reply_type \
						io/operations/response/has_solicited_reply_type \
						io/operations/response/clear \
						options/default \
						options/options \
						options/specs \
						options/deserialize/parse_arg \
						options/deserialize/pick_option \
						options/deserialize/posarg \
						options/deserialize/set_option \
						utils/string \
						utils/char \
						utils/hex \
						utils/int \
						utils/double \
						utils/time \
						utils/rtt \
						utils/net \
						utils/checksum \
						error/base \
						error/options \
						out/help \
						out/usage \
						out/version \
                        out/icmp_error \
						out/ping


SOURCES_FILE_NAMES_WITH_EXT := $(foreach file, $(SOURCES_FILE_NAMES), $(basename $(file))$(SOURCES_FILE_EXTENSION))
DIRECTORIES := $(sort $(dir $(SOURCES_FILE_NAMES_WITH_EXT)))
SORTED_COMPLETE_SOURCES_FILE_NAMES := $(foreach directory, $(DIRECTORIES), \
    	$(sort $(foreach file, $(SOURCES_FILE_NAMES_WITH_EXT), \
        	$(if $(filter $(directory), $(dir $(file))), $(file), ))))

#* Data *#

SOURCES			:= $(addprefix $(SOURCES_DIR_PATH)/, $(SORTED_COMPLETE_SOURCES_FILE_NAMES))
OBJECTS			:= $(addprefix $(OBJECTS_DIR_PATH)/, $(SORTED_COMPLETE_SOURCES_FILE_NAMES:%$(SOURCES_FILE_EXTENSION)=%.o))
DEPENDENCIES	:= $(OBJECTS:%.o=%.d)
HEADERS			:= $(addprefix -I , $(HEADERS_DIR_PATHS))

#* *************************************************************************** *#
#* *                              CONSTANTS                                  * *#
#* *************************************************************************** *#

# Text formatting
BOLD			:=		\033[1m
ITALIC			:=		\033[3m
UNDERLINE		:=		\033[4m
STRIKETHROUGH	:=		\033[9m

# Color codes
RED			:=		\033[0;31m
GREEN		:=		\033[0;32m
YELLOW		:=		\033[0;33m
BLUE		:=		\033[0;34m
PURPLE		:=		\033[0;35m
CYAN		:=		\033[0;36m
ORANGE		:=		\033[0;38;5;209m
GRAY		:=		\033[0;37m
RESET		:=		\033[0m

#* *************************************************************************** *#
#* *                                 ACTIONS                                 * *#
#* *************************************************************************** *#

# To run ping needs one of:
# - Raw ICMP socket capabilities (cf. CAP_NET_RAWIO).
# - Unprivileged ICMP datagram sockets capabilities (IPv4 whitelist: /proc/sys/net/ipv4/ping_group_range. IPv6 whitelist: ???).
# Here are some used strategies from least to most dangerous:
# 1. [iputils] Set CAP_NET_RAW capabilities to the executable file. Use 'setcap cap_net_raw+ep $(EXECUTABLE)'.
# 2. [inetutils] Set the 'setuid' flag as root to the executable file. Use 'chown root:root $(EXECUTABLE)' and 'u+s' $(EXECUTABLE)'.
# 3. Run the program as ROOT (su, sudo...)
# 4. Rely on unprivileged ICMP datagram sockets.

USE_CAPNET_RAW	?= 1
USE_SETUID		?= 0

define enable_net_raw_capabilities
	if ! command -v setcap >/dev/null 2>&1; then \
		echo "❌ $(ORANGE)Binary 'setcap' not found: $(GRAY)failed to set CAP_NET_RAW capabilities on '$(1)'.$(RESET)"; \
	elif setcap cap_net_raw+ep $(1) 2>/dev/null; then \
		echo "✅ $(GREEN)Successfully set CAP_NET_RAW capabilities on '$(1)'.$(RESET)"; \
	else \
		echo "❌ $(ORANGE)Not enough permissions: $(GRAY)failed to set CAP_NET_RAW capabilities on '$(1)'.$(RESET)"; \
	fi
endef

define enable_setuid_flag
	if chown root:root $(1) 2>/dev/null && chmod u+s $(1) 2>/dev/null; then \
		echo "✅ $(GREEN)Successfully set SetUID flag on '$(1)'.$(RESET)"; \
	else \
		echo "❌ $(ORANGE)Not enough permissions: $(GRAY)failed to set SetUID flag on '$(1)'.$(RESET)"; \
	fi
endef

define no_privileges
	echo "📍 $(ORANGE) No privileges set: $(GRAY)run '$(1)' as root or with appropriate capabilities.$(RESET)"
endef

define set_ping_executable_privileges
	@if [ "$(USE_CAPNET_RAW)" -ne 0 ]; then \
		$(call enable_net_raw_capabilities,$(1)); \
	elif [ "$(USE_SETUID)" -ne 0 ]; then \
		$(call enable_setuid_flag,$(1)); \
	else \
		$(call no_privileges,$(1)); \
	fi
endef

# define enable_setuid_flag
# 	if [ "$$(id -u)" -eq 0 ]; then \
# 		echo "🔸 $(ORANGE)Running as ROOT: $(GRAY)Set setuid flag for '$(1)' executable."; \
# 		chown root:root $(1); \
# 		chmod u+s $(1); \
# 	fi
# endef

# define set_ping_executable_privileges
# 	if [ "$$(id -u)" -eq 0 ]; then \
# 		$(call enable_net_raw_capabilities,$(1)) || $(call enable_setuid_flag,$(1)); \
# 	else \
# 		echo "🔸 $(ORANGE)Not running as ROOT: $(GRAY)Skipping setting CAP_NET_RAW capabilities and setuid flag for '$(1)' executable."; \
# 		echo "   $(GRAY)You'll rely on unprivileged ICMP datagram sockets, running the programme as root or any other method to obtain the required permissions."; \
# 	fi
# endef

#* *************************************************************************** *#
#* *                               MESSAGES                                  * *#
#* *************************************************************************** *#

define make_successful
	echo "🌟 $(GREEN)$(BOLD)Make successful$(RESET) 🌟"
endef

define linkage_message
	echo "🔗 $(YELLOW)Linking $(BOLD)$(CYAN)$@$(RESET)$(YELLOW)...$(RESET)"
endef

define clean_message
		echo "🗑️🧹 $(ORANGE)Cleaning up object files...$(RESET)"
endef

define fclean_message
		echo "🗑️🧹 $(ORANGE)Cleaning up artefacts...$(RESET)"
endef

define build_object_message
	echo "Creating $(nodir $<)"
endef

define build_object_message
		echo "    $(YELLOW)•$(RESET) $(CYAN)$(notdir $<)$(RESET)"
endef

LAST_DIR	:=
define build_object_dir_and_message
	if [ "$(dir $@)" != "$(LAST_DIR)" ]; then \
		mkdir -p $(dir $@); \
		echo "$(CYAN)Building object files in directory $(BOLD)./$(patsubst %/,%,$(dir $@))$(RESET)"; \
	fi
	$(eval LAST_DIR := $(dir $@))
endef

#* *************************************************************************** *#
#* *                                  RULES                                  * *#
#* *************************************************************************** *#

all: $(ARTEFACT_NAME)

# Rule to build the final executable/shared object/...
$(ARTEFACT_NAME): $(OBJECTS)
	@$(call linkage_message)
	@$(CC) $(CFLAGS) $(HEADERS) -o $@ $(OBJECTS) $(LD_FLAGS) $(LIBFT_MINI_LD_FLAGS)
	@$(call set_ping_executable_privileges,$(ARTEFACT_NAME))
	@$(call make_successful)

# Rule to build object and dependency files (.o & .d) from source files (.c)
-include $(DEPENDENCIES) # Include the header files if they exist, to take them into account. Fail silently if needed.
$(OBJECTS_DIR_PATH)/%.o: $(SOURCES_DIR_PATH)/%$(SOURCES_FILE_EXTENSION)
	@$(call build_object_dir_and_message)
	@$(call build_object_message)
	@$(CC) $(CFLAGS) -MMD -MP -MF $(@:%.o=%.d) $(HEADERS) -c $< -o $@

# Rule to delete all objects (.o) and dependencies (.d).
clean:
	@$(call clean_message)
	@rm -rf $(OBJECTS_DIR_PATH)

# Rule to delete all objects (.o), dependencies (.d) and artifact (.a, .so, .dll, ...).
fclean:
	@$(call fclean_message)
	@rm -rf $(OBJECTS_DIR_PATH)
	@rm -f $(ARTEFACT_NAME)

# Rule to clean all and build it everything from scratch again.
re: fclean
	@$(MAKE) all

debug: all
optimize: all
sanitize: all

.PHONY: clean fclean re debug optimize
