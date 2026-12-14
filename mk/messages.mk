# Usage: include mk/messages.mk

#* *************************************************************************** *#
#* *                               REQUIREMENTS                              * *#
#* *************************************************************************** *#

messages.required_variables := RESET BOLD GREEN YELLOW CYAN ORANGE

$(foreach variable,$(messages.required_variables),$(if $(strip $($(variable))),,$(error $(variable) is undefined or empty)))

#* *************************************************************************** *#
#* *                                 HELPERS                                 * *#
#* *************************************************************************** *#

define messages.print
    printf '%s\n' "$(1)"
endef

#* *************************************************************************** *#
#* *                                 MESSAGES                                * *#
#* *************************************************************************** *#

define messages.build_object
    $(call messages.print,  $(YELLOW)•$(RESET) $(CYAN)$(1)$(RESET))
endef

define messages.compiling_once
    $(if $(messages.compiling_done),,$(eval messages.compiling_done := 1)$(call messages.compiling))
endef

define messages.compiling
    $(call messages.print,🔨 $(YELLOW)Compiling:$(RESET))
endef

define messages.link
    $(call messages.print,🔗 $(YELLOW)Linking $(BOLD)$(CYAN)$(1)$(RESET)$(YELLOW)...$(RESET))
endef

define messages.success
    $(call messages.print,🌟 $(GREEN)$(BOLD)Make successful$(RESET) 🌟)
endef

define messages.clean
    $(call messages.print,🗑️🧹 $(ORANGE)Cleaning up intermediate files...$(RESET))
endef

define messages.fclean
    $(call messages.print,🗑️🧹 $(ORANGE)Cleaning up artefacts...$(RESET))
endef
