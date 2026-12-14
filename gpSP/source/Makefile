HAVE_DYNAREC ?= 0
ifeq ($(HAVE_DYNAREC), 1)
NAME = gpsp1_dyninit
OBJDIR ?= obj2_dyninit
else
NAME = gpsp1_nodrc
OBJDIR ?= obj2_nodrc
endif
GPSP = src
USE_FILEMAP = 0

APP_SRCS = gpsp_fp extra scr_update keytrn
APP_OBJS1 = $(APP_SRCS:%=$(OBJDIR)/app/%.o)

GPSP_SRCS_C = main gba_memory sound input cheats savestate gbp rfu serial serial_proto prof
GPSP_SRCS_CC = cpu video
ifeq ($(HAVE_DYNAREC), 1)
GPSP_SRCS_C += cpu_threaded
endif
GPSP_OBJS = $(GPSP_SRCS_C:%=$(OBJDIR)/gpsp/%.o) $(GPSP_SRCS_CC:%=$(OBJDIR)/gpsp/%.o) $(OBJDIR)/gpsp/bios_data.o
ifeq ($(HAVE_DYNAREC), 1)
GPSP_OBJS += $(OBJDIR)/gpsp/arm/arm_stub.o
endif
APP_OBJS2 = $(GPSP_OBJS)

SYS_EXTRA = syscode
include ../buildinc.make

SYS_CFLAGS += -DCXX_SUPPORT
CXXFLAGS := $(CFLAGS) -std=c++14 -fno-exceptions -fno-rtti -Wno-narrowing

APP_CFLAGS += -I$(GPSP) -I$(GPSP)/compat -I$(SYSDIR)
ROM_BUFFER_SIZE ?= 3
APP_CFLAGS += -DROM_BUFFER_SIZE=$(ROM_BUFFER_SIZE) -DPC_BUILD=0 -DFP_NO_SOUND
ifneq ($(GPSP_HEAP_RESERVE),)
APP_CFLAGS += -DGPSP_HEAP_RESERVE=$(GPSP_HEAP_RESERVE)
endif
ROM_BRANCH_HASH_BITS ?= 16
ROM_TRANSLATION_CACHE_SIZE ?= 0x40000
RAM_TRANSLATION_CACHE_SIZE ?= 0x20000
ifeq ($(HAVE_DYNAREC), 1)
APP_CFLAGS += -DHAVE_DYNAREC -DARM_ARCH -DROM_TRANSLATION_CACHE_SIZE=$(ROM_TRANSLATION_CACHE_SIZE) -DRAM_TRANSLATION_CACHE_SIZE=$(RAM_TRANSLATION_CACHE_SIZE) -DROM_BRANCH_HASH_BITS=$(ROM_BRANCH_HASH_BITS)
else
APP_CFLAGS += -DNO_DYNAREC
endif
APP_CFLAGS += -DFPBIN_DIR='"fpbin/"'
SYS_CFLAGS += -DFPBIN_DIR='"fpbin/"'
APP_CFLAGS += -Wno-unused -Wno-unused-parameter -Wno-sign-compare -Wno-missing-field-initializers
APP_CFLAGS += -Wno-strict-aliasing -Wno-implicit-function-declaration

ifeq ($(GPSP_PROFILE), 1)
APP_CFLAGS += -DGPSP_PROFILE
endif
ifeq ($(SMC_SELECTIVE), 1)
APP_CFLAGS += -DSMC_SELECTIVE
endif
ifeq ($(O2_HOT), 1)
APP_CFLAGS += -DO2_HOT
endif
ifeq ($(SMC_REUSE_SLOT), 1)
APP_CFLAGS += -DSMC_REUSE_SLOT
endif
ifeq ($(FB_ALIAS), 1)
APP_CFLAGS += -DFB_ALIAS
endif
ifeq ($(GPSP_RETRANS), 1)
APP_CFLAGS += -DGPSP_RETRANS
endif
ifeq ($(GPSP_EXEC), 1)
APP_CFLAGS += -DGPSP_EXEC
endif
ifeq ($(LAZY_ROM_EXITS), 1)
APP_CFLAGS += -DLAZY_ROM_EXITS
endif
ifeq ($(SMC_ALERT_SELECTIVE), 1)
APP_CFLAGS += -DSMC_ALERT_SELECTIVE
endif
ifeq ($(STATE_BUF_FROM_ROMBUF), 1)
APP_CFLAGS += -DSTATE_BUF_FROM_ROMBUF
endif
ifeq ($(ROM_HOT_KEEP), 1)
APP_CFLAGS += -DROM_HOT_KEEP -DROM_HOT_KEEP_BYTES=0x10000
endif
ifeq ($(ROM_PAGE_16K), 1)
APP_CFLAGS += -DROM_PAGE_16K
endif
ifeq ($(ROM_PREFETCH), 1)
APP_CFLAGS += -DROM_PREFETCH
endif
ifeq ($(NO_SAVESTATE), 1)
APP_CFLAGS += -DNO_SAVESTATE
endif
ifeq ($(ROM_BLOCKSIZE_KB),)
ROM_BLOCKSIZE_KB := 1024
endif
APP_CFLAGS += -DROM_BLOCKSIZE_KB=$(ROM_BLOCKSIZE_KB)
ifeq ($(GPSP_STATE_BUF_ONDEMAND), 1)
APP_CFLAGS += -DGPSP_STATE_BUF_ONDEMAND
endif

APP_CXXFLAGS := $(APP_CFLAGS)
APP_CFLAGS += -std=c99 -pedantic
ifeq ($(GPSP_PROFILE), 1)
APP_CXXFLAGS += -DGPSP_PROFILE
endif

# Per-hot-file speed experiment (approved): -O2 for heavy emulation paths.
$(OBJDIR)/gpsp/gba_memory.o: APP_CFLAGS := $(subst -Os,-O2,$(APP_CFLAGS))
$(OBJDIR)/gpsp/cpu.o: APP_CXXFLAGS := $(subst -Os,-O2,$(APP_CXXFLAGS))
$(OBJDIR)/gpsp/video.o: APP_CXXFLAGS := $(subst -Os,-O2,$(APP_CXXFLAGS))
ifeq ($(CPU_THREADED_O2), 1)
$(OBJDIR)/gpsp/cpu_threaded.o: CFLAGS := $(subst -Os,-O2,$(CFLAGS))
endif
ifeq ($(CPU_THREADED_ARM), 1)
$(OBJDIR)/gpsp/cpu_threaded.o: CFLAGS := $(subst -mthumb,-marm,$(subst -Os,-O2,$(CFLAGS)))
endif

$(OBJDIR)/app/%.o: %.cpp | objdir
	$(call compile_cxx,$(APP_CXXFLAGS))

$(OBJDIR)/gpsp/%.o: $(GPSP)/%.c | objdir
	$(call compile_cc,$(APP_CFLAGS))

$(OBJDIR)/gpsp/%.o: $(GPSP)/%.cc | objdir
	$(call compile_cxx,$(APP_CXXFLAGS))

$(OBJDIR)/gpsp/%.o: $(GPSP)/%.S | objdir
	$(call compile_asm,-I$(GPSP) -I$(SYSDIR))

ifeq ($(HAVE_DYNAREC), 1)
GPSP_ASM_DEFS := -DHAVE_DYNAREC -DARM_ARCH -DROM_TRANSLATION_CACHE_SIZE=$(ROM_TRANSLATION_CACHE_SIZE) -DRAM_TRANSLATION_CACHE_SIZE=$(RAM_TRANSLATION_CACHE_SIZE)
ifeq ($(GPSP_PROFILE), 1)
GPSP_ASM_DEFS += -DGPSP_PROFILE
endif
ifeq ($(SMC_SELECTIVE), 1)
GPSP_ASM_DEFS += -DSMC_SELECTIVE
endif
ifeq ($(LAZY_ROM_EXITS), 1)
GPSP_ASM_DEFS += -DLAZY_ROM_EXITS
endif
$(OBJDIR)/gpsp/arm/arm_stub.o: $(GPSP)/arm/arm_stub.S | objdir
	@mkdir -p $(dir $@)
	$(call compile_asm,-I$(GPSP) -I$(SYSDIR) $(GPSP_ASM_DEFS))
endif
