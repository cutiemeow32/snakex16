###############################################################################
### Generic Makefile for cc65 projects - full version with abstract options ###
### V1.3.0(w) 2010 - 2013 Oliver Schmidt & Patryk "Silver Dream !" Łogiewa  ###
###############################################################################

###############################################################################
### In order to override defaults - values can be assigned to the variables ###
###############################################################################

# Space or comma separated list of cc65 supported target platforms to build for.
# Default: c64 (lowercase!)
TARGETS := cx16

# Name of the final, single-file executable.
# Default: name of the current dir with target name appended
PROGRAM_US := SNKX16US
PROGRAM_GB := SNKX16GB

# Path(s) to additional libraries required for linking the program
# Use only if you don't want to place copies of the libraries in SRCDIR
# Default: none
LIBS    :=

# Custom linker configuration file
# Use only if you don't want to place it in SRCDIR
# Default: none
CONFIG  := 

# Additional C compiler flags and options.
# Default: none
CFLAGS  = -Igen

# Additional assembler flags and options.
# Default: none
ASFLAGS =

# Additional linker flags and options.
# Default: none
LDFLAGS =

# Path to the directory containing C and ASM sources.
# Default: src
SRCDIR :=

# Path to the directory where object files are to be stored (inside respective target subdirectories).
# Default: obj
OBJDIR :=

# Optional commands used before starting the emulation process, and after finishing it.
# Default: none
# Examples
#PREEMUCMD := osascript -e "tell application \"System Events\" to set isRunning to (name of processes) contains \"X11.bin\"" -e "if isRunning is true then tell application \"X11\" to activate"
#PREEMUCMD := osascript -e "tell application \"X11\" to activate"
#POSTEMUCMD := osascript -e "tell application \"System Events\" to tell process \"X11\" to set visible to false"
#POSTEMUCMD := osascript -e "tell application \"Terminal\" to activate"
PREEMUCMD :=
POSTEMUCMD :=

# On Windows machines VICE emulators may not be available in the PATH by default.
# In such case, please set the variable below to point to directory containing
# VICE emulators. 
#VICE_HOME := "C:\Program Files\WinVICE-2.2-x86\"
VICE_HOME :=

# Options state file name. You should not need to change this, but for those
# rare cases when you feel you really need to name it differently - here you are
STATEFILE := Makefile.options

# Specify python interpreter
PYTHON := python3

###################################################################################
####  DO NOT EDIT BELOW THIS LINE, UNLESS YOU REALLY KNOW WHAT YOU ARE DOING!  ####
###################################################################################

###################################################################################
### Mapping abstract options to the actual compiler, assembler and linker flags ###
### Predefined compiler, assembler and linker flags, used with abstract options ###
### valid for 2.14.x. Consult the documentation of your cc65 version before use ###
###################################################################################
ALL_OBJECTS := 
# Compiler flags used to tell the compiler to optimise for SPEED
define _optspeed_
  CFLAGS += -Oris
endef

# Compiler flags used to tell the compiler to optimise for SIZE
define _optsize_
  CFLAGS += -Or
endef

# Compiler and assembler flags for generating listings
define _listing_
  CFLAGS += --listing $$(@:.o=.lst)
  ASFLAGS += --listing $$(@:.o=.lst)
  REMOVES += $(addsuffix .lst,$(basename $(ALL_OBJECTS)))
endef

# Linker flags for generating map file
define _mapfile_
  LDFLAGS += --mapfile $$@.map
  REMOVES += $(patsubst %,%.map,$(PROGRAMS))
endef

# Linker flags for generating VICE label file
define _labelfile_
  LDFLAGS += -Ln $$@.lbl
  REMOVES += $(patsubst %,%.lbl,$(PROGRAMS))
endef

# Linker flags for generating a debug file
define _debugfile_
  LDFLAGS += -Wl --dbgfile,$$@.dbg
  REMOVES += $(patsubst %,%.dbg,$(PROGRAMS))
endef

###############################################################################
###  Defaults to be used if nothing defined in the editable sections above  ###
###############################################################################

# Presume the C64 target like the cl65 compile & link utility does.
# Set TARGETS to override.
ifeq ($(TARGETS),)
  TARGETS := cx16
endif

# Presume we're in a project directory so name the program like the current
# directory. Set PROGRAM to override.
ifeq ($(PROGRAM),)
  PROGRAM := $(notdir $(CURDIR))
endif

# Presume the C and asm source files to be located in the subdirectory 'src'.
# Set SRCDIR to override.
ifeq ($(SRCDIR),)
  SRCDIR := src
endif

# Presume the object and dependency files to be located in the subdirectory
# 'obj' (which will be created). Set OBJDIR to override.
ifeq ($(OBJDIR),)
  OBJDIR := obj
endif
TARGETOBJDIR := $(OBJDIR)/$(TARGETS)


###############################################################################
### The magic begins                                                        ###
###############################################################################

# The "Native Win32" GNU Make contains quite some workarounds to get along with
# cmd.exe as shell. However it does not provide means to determine that it does
# actually activate those workarounds. Especially $(SHELL) does NOT contain the
# value 'cmd.exe'. So the usual way to determine if cmd.exe is being used is to
# execute the command 'echo' without any parameters. Only cmd.exe will return a
# non-empty string - saying 'ECHO is on/off'.
#
# Many "Native Win32" programs accept '/' as directory delimiter just fine. How-
# ever the internal commands of cmd.exe generally require '\' to be used.
#
# cmd.exe has an internal command 'mkdir' that doesn't understand nor require a
# '-p' to create parent directories as needed.
#
# cmd.exe has an internal command 'del' that reports a syntax error if executed
# without any file so make sure to call it only if there's an actual argument.
ifeq ($(shell echo),)
  MKDIR = mkdir -p $1
  RMDIR = rmdir $1
  RMFILES = $(RM) $1
else
  MKDIR = mkdir $(subst /,\,$1)
  RMDIR = rmdir $(subst /,\,$1)
  RMFILES = $(if $1,del /f $(subst /,\,$1))
endif
COMMA := ,
SPACE := $(N/A) $(N/A)
define NEWLINE


endef
# Note: Do not remove any of the two empty lines above !

TARGETLIST := $(subst $(COMMA),$(SPACE),$(TARGETS))

ifeq ($(words $(TARGETLIST)),1)

GENDIR := gen

# Set SOURCES to something like 'src/foo.c src/bar.s'.
# Use of assembler files with names ending differently than .s is deprecated!
SOURCES := $(wildcard $(SRCDIR)/*.c)
SOURCES += $(wildcard $(SRCDIR)/*.s)
SOURCES += $(wildcard $(SRCDIR)/*.asm)
SOURCES += $(wildcard $(SRCDIR)/*.a65)

# Add to SOURCES something like 'src/c64/me.c src/c64/too.s'.
# Use of assembler files with names ending differently than .s is deprecated!
SOURCES += $(wildcard $(SRCDIR)/$(TARGETLIST)/*.c)
SOURCES += $(wildcard $(SRCDIR)/$(TARGETLIST)/*.s)
SOURCES += $(wildcard $(SRCDIR)/$(TARGETLIST)/*.asm)
SOURCES += $(wildcard $(SRCDIR)/$(TARGETLIST)/*.a65)

SOURCES += $(GENDIR)/version.c


# Add to LIBS something like 'src/foo.lib src/c64/bar.lib'.
LIBS += $(wildcard $(SRCDIR)/*.lib)
LIBS += $(wildcard $(SRCDIR)/$(TARGETLIST)/*.lib)

# Add to CONFIG something like 'src/c64/bar.cfg src/foo.cfg'.
CONFIG += $(wildcard $(SRCDIR)/$(TARGETLIST)/*.cfg)
CONFIG += $(wildcard $(SRCDIR)/*.cfg)

# Select CONFIG file to use. Target specific configs have higher priority.
ifneq ($(word 2,$(CONFIG)),)
  CONFIG := $(firstword $(CONFIG))
  $(info Using config file $(CONFIG) for linking)
endif

.SUFFIXES:
.PHONY: all test clean zap love

ifeq ($(REGION),)
all: $(PROGRAMS)
else
all: all_$(REGION)
endif

-include $(DEPENDS)
-include $(STATEFILE)

# If OPTIONS are given on the command line then save them to STATEFILE
# if (and only if) they have actually changed. But if OPTIONS are not
# given on the command line then load them from STATEFILE. Have object
# files depend on STATEFILE only if it actually exists.
ifeq ($(origin OPTIONS),command line)
  ifneq ($(OPTIONS),$(_OPTIONS_))
    ifeq ($(OPTIONS),)
      $(info Removing OPTIONS)
      $(shell $(RM) $(STATEFILE))
      $(eval $(STATEFILE):)
    else
      $(info Saving OPTIONS=$(OPTIONS))
      $(shell echo _OPTIONS_=$(OPTIONS) > $(STATEFILE))
    endif
    $(eval $(OBJECTS): $(STATEFILE))
  endif
else
  ifeq ($(origin _OPTIONS_),file)
    $(info Using saved OPTIONS=$(_OPTIONS_))
    OPTIONS = $(_OPTIONS_)
    $(eval $(OBJECTS): $(STATEFILE))
  endif
endif
ifeq ($(VARIANT),pc)
CFLAGS += -Dreboot=poweroff
endif
# Transform the abstract OPTIONS to the actual cc65 options.
$(foreach o,$(subst $(COMMA),$(SPACE),$(OPTIONS)),$(eval $(_$o_)))

# Strip potential variant suffix from the actual cc65 target.
CC65TARGET := $(firstword $(subst .,$(SPACE),$(TARGETLIST)))

# The remaining targets.
$(CONFIG):

vpath %.c $(SRCDIR)/$(TARGETLIST) $(SRCDIR)
vpath %.s $(SRCDIR)/$(TARGETLIST) $(SRCDIR)
vpath %.c $(GENDIR) $(SRCDIR)
vpath %.asm $(SRCDIR)/$(TARGETLIST) $(SRCDIR)
vpath %.a65 $(SRCDIR)/$(TARGETLIST) $(SRCDIR)
vpath %.png $(SRCDIR)/$(TARGETLIST) $(SRCDIR)
ZSM_FILES = $(wildcard res/*.ZSM)
ZSM_DEST_FILES = $(patsubst res/%,%,$(ZSM_FILES))
ZSMKIT.BIN: zsmkit/lib/zsmkit-a000.bin
	cp $< $@
zsmkit/lib/zsmkit-a000.bin:
	@git submodule update --init zsmkit
	@mkdir -p zsmkit/lib
	@make -C zsmkit 
%.ZSM: res/%.ZSM
	cp $< $@
copy_files: $(ZSM_DEST_FILES)

GENFILES := 
gen/:
	@mkdir -p $@

$(GENDIR)/version.h: gen/
	@echo scrips/gen_version.py
	@$(PYTHON) ./scripts/gen_version.py

$(SRCDIR)/sintable.bin:
	@echo scripts/sin.py
	@$(PYTHON) ./scripts/sin.py

GENFILES += $(GENDIR)/version.h $(GENDIR)/version.c $(SRCDIR)/sintable.bin
CFLAGS += -I$(GENDIR)
genfiles: gen/ $(GENFILES) ZSMKIT.BIN
.PHONY: genfiles $(GENFILES)
ALL_DEPENDS :=
ALL_OBJECTS := 
ALL_TESTS :=
LOCALE_FILES := 
define regional_variant
# Set PROGRAM_<variant> to something like 'myprog.prg'.
override PROGRAM_$2 := $$(PROGRAM_$2).PRG
LOCALE_FILES += $2.LOC
all_$1: $$(PROGRAM_$2)
PROGRAMS += $$(PROGRAM_$2)
# Set OBJECTS to something like 'obj/c64/us/foo.o obj/c64/gb/bar.o'.
OBJECTS_$2 := $$(addsuffix .o,$$(basename $$(addprefix $$(TARGETOBJDIR)/$1/,$$(notdir $$(SOURCES)))))
ALL_OBJECTS += $$(OBJECTS_$2)
# Set DEPENDS to something like 'obj/c64/us/foo.d obj/c64/gb/bar.d'.
DEPENDS_$2 := $$(OBJECTS_$2:.o=.d)
$$(TARGETOBJDIR)/$1:
	$$(call MKDIR,$$@)
$$(TARGETOBJDIR)/$1/%.o: %.c | $$(TARGETOBJDIR)/$1 genfiles
	cl65 -D$3 -t $$(CC65TARGET) -c --create-dep $$(@:.o=.d) $$(CFLAGS) -o $$@ $$<

$$(TARGETOBJDIR)/$1/%.o: %.s | $$(TARGETOBJDIR)/$1 genfiles
	cl65 -D$3 -t $$(CC65TARGET) -c --create-dep $$(@:.o=.d) $$(ASFLAGS) -o $$@ $$<

$$(TARGETOBJDIR)/$1/%.o: %.asm | $$(TARGETOBJDIR)/$1 genfiles
	cl65 -D$3 -t $$(CC65TARGET) -c --create-dep $$(@:.o=.d) $$(ASFLAGS) -o $$@ $$<

$$(TARGETOBJDIR)/$1/%.o: %.a65 | $$(TARGETOBJDIR)/$1 genfiles
	cl65 -D$3 -t $$(CC65TARGET) -c --create-dep $$(@:.o=.d) $$(ASFLAGS) -o $$@ $$<

$2.LOC: $$(TARGETOBJDIR)/$1/lang.o

$$(PROGRAM_$2): $$(CONFIG) $$(OBJECTS_$2) $$(LIBS) copy_files $2.LOC
	cl65 -D$3 -t $$(CC65TARGET) $$(LDFLAGS) -o $$@ $$(patsubst %.cfg,-C %.cfg,$$(CONFIG)) $$(OBJECTS_$2) $$(LIBS)

ifeq ($$(BREAKPOINT),)
test_$1: $$(PROGRAM_$2)
	x16emu -joy1 -fsroot . -debug -prg $$< -run
box16_$1: $$(PROGRAM_$2)
	box16 -hypercall_path . -sym $$(PROGRAM_$2).lbl -run -prg $$<
else
test_$1: $$(PROGRAM_$2)
	x16emu -joy1 -fsroot . -debug $$(shell $$(PYTHON) ./scripts/get_symbol_address.py $$<.lbl $$(BREAKPOINT)) -prg $$< -run
box16_$1: $$(PROGRAM_$2)
	box16 -hypercall_path . -debug $$(shell $$(PYTHON) ./scripts/get_symbol_address.py $$<.lbl $$(BREAKPOINT)) -sym $$(PROGRAM_$2).lbl -run -prg $$<
endif
endef
$(eval $(call regional_variant,us,US,AMERICAN))
$(eval $(call regional_variant,gb,GB,BRITISH))
.PHONY: $(PROGRAMS) all
all: $(PROGRAMS)
$(PROGRAMS): genfiles
$(ALL_OBJECTS): $(GENFILES) genfiles
ifeq ($(REGION),)
test: test_gb
box16: box16_gb
else
test: test_$(REGION)
box16: box16_$(REGION)
endif

clean:
	$(call RMFILES,$(ALL_OBJECTS))
	$(call RMFILES,$(ALL_DEPENDS))
	$(call RMFILES,$(REMOVES))
	$(call RMFILES,$(PROGRAMS))
	$(call RMFILES,$(GENFILES))
	$(call RMFILES,$(ZSM_DEST_FILES))
	$(call RMFILES,$(wildcard dump-*.bin))
	$(call RMFILES,dump.bin)
	$(call RMFILES,$(wildcard *.BIN))
	$(call RMFILES,$(wildcard *.LOC))
	$(call RMFILES,$(wildcard *.PRG))
	$(call RMFILES,$(wildcard dist/*.PRG))
	$(call RMFILES,$(wildcard dist/*.BIN))
	$(call RMFILES,$(wildcard dist/*.LOC))
	$(call RMFILES,$(wildcard dist/*.ZSM))
	$(call RMFILES,$(wildcard *.lbl))
	$(call RMFILES,dist.zip)
	$(call RMFILES,CONFIG.SNAKE)

else # $(words $(TARGETLIST)),1

all test clean:
	$(foreach t,$(TARGETLIST),$(MAKE) TARGETS=$t $@$(NEWLINE))

endif # $(words $(TARGETLIST)),1

OBJDIRLIST := $(wildcard $(OBJDIR)/*)

zap:
	$(foreach o,$(OBJDIRLIST),-$(call RMFILES,$o/*.o $o/*.d $o/*.lst)$(NEWLINE))
	$(foreach o,$(OBJDIRLIST),-$(call RMDIR,$o)$(NEWLINE))
	-$(call RMDIR,$(OBJDIR))
	-$(call RMFILES,$(basename $(PROGRAM)).* $(STATEFILE))

love:
	@echo "Not war, eh?"

###################################################################
###  Place your additional targets in the additional Makefiles  ###
### in the same directory - their names have to end with ".mk"! ###
###################################################################
-include *.mk
