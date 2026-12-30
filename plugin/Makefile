#---------------------------------------------------------------------------------
# DS345 VSH plugin. Needs PSL1GHT with PRX support (December 2026 or newer):
#   export PS3DEV=/usr/local/ps3dev PSL1GHT=$PS3DEV; make -C plugin
# From PSL1GHT's templates/vsh-plugin.
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment. export PSL1GHT=<path>")
endif

include $(PSL1GHT)/ppu_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# INCLUDES is a list of directories containing extra header files
#---------------------------------------------------------------------------------
TARGET		:=	ds45pad_vsh
BUILD		:=	build
SOURCES		:=	. ../src
INCLUDES	:=	compat ../src

# Optional overrides of SYS_MODULE_INFO:
#MODULE_NAME	:=	mymodule
#MODULE_VERSION	:=	1.0
#MODULE_ATTRIBUTES	:=	0

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
CFLAGS		=	-O2 -Wall -Wextra -std=gnu11 -mcpu=cell -DPSL1GHT_PLUGIN $(MACHDEP) $(INCLUDE)
CXXFLAGS	=	$(CFLAGS)
ASFLAGS		=	$(MACHDEP) $(INCLUDE)

# -nostdlib: no newlib, no libgcc unless listed in LIBS, no start files.
LDFLAGS		=	$(MACHDEP) -nostdlib -Wl,-Map,$(notdir $@).map

#---------------------------------------------------------------------------------
# libraries: lv2 calls (threads, timers, ...), then the XMB's exports, then
# libgcc for compiler helpers
#---------------------------------------------------------------------------------
LIBS		:=	-llv2 -lvsh -lgcc

# HEN/Cobra load a VSH plugin only if the file is at least as long as its SCE
# header says (header + ELF size); a signed module is shorter, so pad it.
SPRX_FLAGS	:=	--pad

LIBDIRS		:=

#---------------------------------------------------------------------------------
# no real need to edit anything past this point
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR	:=	$(CURDIR)/$(BUILD)
export BUILDDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	main.c native.c
CPPFILES	:=
sFILES		:=
SFILES		:=

ifeq ($(strip $(CPPFILES)),)
	export LD	:=	$(CC)
else
	export LD	:=	$(CXX)
endif

export OFILES	:=	$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(sFILES:.s=.o) $(SFILES:.S=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES), -I$(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					$(LIBPSL1GHT_INC) \
					-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib) \
					$(LIBPSL1GHT_LIB)

.PHONY: $(BUILD) clean

#---------------------------------------------------------------------------------
$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).prx $(OUTPUT).prx.elf $(OUTPUT).sprx

#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
all: $(OUTPUT).sprx

$(OUTPUT).prx: $(OFILES)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
