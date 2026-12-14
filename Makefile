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

# Project
NAME                := ft_ping

# Compilation
CC                  := $(COMPILATION_TOOLCHAIN_RUNNER) gcc
CFLAGS              := -Wall -Wextra -Werror -O3

# Linkage
LDFLAGS             :=
LDLIBS              := -lm

# Artefact
ARTEFACT_NAME       := $(NAME)

#* *************************************************************************** *#
#* *                                 SETTINGS                                * *#
#* *************************************************************************** *#

# Usage: make DEBUG=1
DEBUG               ?= 0
ifneq ($(DEBUG),0)
    CFLAGS          += -O0 -g3
    CFLAGS          += -DDEBUG=1
else
    CFLAGS          += -DDEBUG=0 -DNDEBUG
endif

# Usage: make SANITIZE=1
SANITIZE            ?= 0
ifneq ($(SANITIZE),0)
    CFLAGS          += -O0 -g3 -fsanitize=address -fsanitize=leak -fsanitize=undefined
endif

#* *************************************************************************** *#
#* *                                  FILES                                  * *#
#* *************************************************************************** *#

#* SOURCES (.c, .s, ...) *#
SOURCES_DIR_PATH    := sources
SOURCES_FILE_NAMES  := main.c \
                       ping.c \
                       ping_address.c \
                       ping_loop.c \
                       ping_context.c \
                       ping_io.c \
                       signal.c \
                       privileges.c \
                       io/socket.c \
                       io/ip.c \
                       io/icmp.c \
                       io/ancillary_data.c \
                       io/operations/request.c \
                       io/operations/request/clear.c \
                       io/operations/request/init.c \
                       io/operations/request/upsert.c \
                       io/operations/request/send.c \
                       io/operations/response.c \
                       io/operations/response/process.c \
                       io/operations/response/is_well_formed.c \
                       io/operations/response/is_solicited.c \
                       io/operations/response/has_echo_reply_type.c \
                       io/operations/response/has_solicited_reply_type.c \
                       io/operations/response/clear.c \
                       options/default.c \
                       options/options.c \
                       options/specs.c \
                       options/deserialize/parse_arg.c \
                       options/deserialize/pick_option.c \
                       options/deserialize/posarg.c \
                       options/deserialize/set_option.c \
                       utils/string.c \
                       utils/char.c \
                       utils/hex.c \
                       utils/int.c \
                       utils/double.c \
                       utils/time.c \
                       utils/rtt.c \
                       utils/net.c \
                       utils/checksum.c \
                       error/base.c \
                       error/options.c \
                       out/help.c \
                       out/usage.c \
                       out/version.c \
                       out/icmp_error.c \
                       out/ping.c

define sources.files_in_directory
    $(foreach file,$(2),$(if $(filter $(1),$(dir $(file))),$(file)))
endef
define sources.sort_by_directory
    $(foreach directory,$(sort $(dir $(1))),$(sort $(call sources.files_in_directory,$(directory),$(1))))
endef

SOURCES             := $(addprefix $(SOURCES_DIR_PATH)/,$(call sources.sort_by_directory,$(SOURCES_FILE_NAMES)))

#* INCLUDES (.h) *#
INCLUDES_DIR_PATH   := includes
INCLUDE_FLAGS       := $(addprefix -I ,$(INCLUDES_DIR_PATH))

#* OBJECT (.o) *#
OBJECTS_DIR_PATH    := objects
OBJECTS             := $(patsubst $(SOURCES_DIR_PATH)/%,$(OBJECTS_DIR_PATH)/%.o,$(SOURCES))

#* DEPENDENCIES (.d) *#
DEPENDENCIES        := $(OBJECTS:%.o=%.d)

#* SETTINGS STAMP *#
BUILD_MODE_STAMP    := $(OBJECTS_DIR_PATH)/.mode-debug$(DEBUG)-sanitize$(SANITIZE).stamp

#* *************************************************************************** *#
#* *                                  UTILS                                  * *#
#* *************************************************************************** *#

include mk/ansi-codes.mk
include mk/messages.mk
include mk/privileges.mk

#* *************************************************************************** *#
#* *                                  RULES                                  * *#
#* *************************************************************************** *#

.DEFAULT_GOAL        := all

.PHONY: all
all: $(ARTEFACT_NAME)

$(ARTEFACT_NAME): $(OBJECTS)
	@$(call messages.link,$@)
	@$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)
	@$(call privileges.set,$@)
	@$(call messages.success)

-include $(DEPENDENCIES)
$(BUILD_MODE_STAMP):
	@mkdir -p $(@D)
	@rm -f $(OBJECTS_DIR_PATH)/.mode-*
	@touch $@

$(OBJECTS_DIR_PATH)/%.c.o: $(SOURCES_DIR_PATH)/%.c $(BUILD_MODE_STAMP)
	@$(call messages.compiling_once)
	@mkdir -p $(@D)
	@$(call messages.build_object,$<)
	@$(CC) $(CFLAGS) -MMD -MP -MF $(@:%.o=%.d) $(INCLUDE_FLAGS) -c $< -o $@

.PHONY: clean
clean:
	@$(call messages.clean)
	@rm -rf $(OBJECTS_DIR_PATH)

.PHONY: fclean
fclean:
	@$(call messages.fclean)
	@rm -rf $(OBJECTS_DIR_PATH)
	@rm -f $(ARTEFACT_NAME)

.PHONY: re
re: fclean
	@$(MAKE) all
