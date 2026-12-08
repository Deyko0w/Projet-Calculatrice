UNAME_S := $(shell uname -s)
EXEC          = app
C_SRCS        = main.c k_csdk.c k_hw.c sdl_emcc.c stat_compat.c libcxx_compat.c
CXX_SRCS      = maths.cc

# Outils
CC_HOST       ?= gcc
CXX_HOST      ?= g++
CROSS_COMPILE ?= arm-linux-gnueabihf-
ifeq ($(UNAME_S),Darwin)
	CROSS_COMPILE = arm-unknown-linux-gnueabihf-
endif
CC_ARM         = $(CROSS_COMPILE)gcc
CXX_ARM        = $(CROSS_COMPILE)g++
EMCC          ?= emcc
EMCXX         ?= em++

# SDL 1.2 (default) or SDL2 (make SDL2=1, host and wasm only; separate object directories)
SDL2 ?= 0
ifeq ($(SDL2),1)
SDLCONFIG     = sdl2-config
SDLDEFS       = -DSDL2
WASM_SDL      = -sUSE_SDL=2
SDLSUFFIX     = _sdl2
else
SDLCONFIG     = sdl-config
SDLDEFS       =
WASM_SDL      = -sUSE_SDL=1
SDLSUFFIX     =
endif

# Repertoires d'objets
HOST_DIR      = pc$(SDLSUFFIX)
ARM_DIR       = g2
WASM_DIR      = wasm$(SDLSUFFIX)

# Generation des listes d'objets
HOST_OBJS     = $(C_SRCS:%.c=$(HOST_DIR)/%.o) $(CXX_SRCS:%.cc=$(HOST_DIR)/%.o)
ARM_OBJS      = $(C_SRCS:%.c=$(ARM_DIR)/%.o) $(CXX_SRCS:%.cc=$(ARM_DIR)/%.o)
WASM_OBJS     = $(C_SRCS:%.c=$(WASM_DIR)/%.o) $(CXX_SRCS:%.cc=$(WASM_DIR)/%.o)

# Flags communs
CFLAGS_COMMON   = -I. -Wall -Wextra -g -DSDL $(SDLDEFS) 
CXXFLAGS_COMMON = $(CFLAGS_COMMON) -std=gnu++17 

# Options Host (PC / Mac)
HOST_CFLAGS   = $(CFLAGS_COMMON) $(shell $(SDLCONFIG) --cflags) -I/opt/homebrew/include
HOST_CXXFLAGS = $(CXXFLAGS_COMMON) $(shell $(SDLCONFIG) --cflags) -I/opt/homebrew/include

ifeq ($(UNAME_S),Darwin)
    # macOS : Ajout du framework Accelerate pour LAPACK/BLAS (dgees, dgeev...)
    HOST_LIBS = $(shell $(SDLCONFIG) --libs)  -framework Accelerate -framework Carbon -lpthread
else
    # Linux PC
    HOST_LIBS = $(shell $(SDLCONFIG) --libs) -lpthread # (pthread: the computations in a thread, k_csdk.c)
endif

# Options ARM (HP Prime G2)
SDL_SYSROOT  ?= $(HOME)/sysroot_arm
LIB_DIR       = $(SDL_SYSROOT)/usr/lib/arm-linux-gnueabihf
PULSE_DIR     = $(LIB_DIR)/pulseaudio

# (no -D_GNU_SOURCE: with the headers of a recent glibc (2.38+), it maps strtol, fscanf... to
# __isoc23_strtol, __isoc23_fscanf... that the glibc of the calculator does not have)
ARM_CFLAGS    = $(CFLAGS_COMMON) -DTARGET_ARM -DHPG2 -I$(SDL_SYSROOT)/usr/include -I$(SDL_SYSROOT)/usr/include/SDL
ARM_CXXFLAGS  = $(CXXFLAGS_COMMON) -DTARGET_ARM -DHPG2 -I$(SDL_SYSROOT)/usr/include -I$(SDL_SYSROOT)/usr/include/SDL
ifeq ($(UNAME_S),Darwin)
	ARM_CXXFLAGS += -DHOST_MACOS
	ARM_CFLAGS += -DHOST_MACOS
	# ARM_CXXFLAGS += -std=gnu++17
	# ARM_CXXFLAGS += -fno-builtin-strtoll -fno-builtin-strtol -fno-builtin-strtoull -fno-builtin-strtoul
	# ARM_CFLAGS += -fno-builtin-strtoll -fno-builtin-strtol -fno-builtin-strtoull -fno-builtin-strtoul
endif
ARM_LIBS      = --sysroot=$(SDL_SYSROOT) -B$(SDL_SYSROOT)/usr/lib -B$(SDL_SYSROOT)/usr/lib/arm-linux-gnueabihf -L$(LIB_DIR) -Llib_arm \
                -Wl,-rpath-link=$(LIB_DIR):$(PULSE_DIR) \
                -Wl,--allow-shlib-undefined \
                -Wl,--unresolved-symbols=ignore-in-shared-libs \
                -lSDL -lpthread # -lSDL_mixer -lSDL_net (pthread: the computations in a thread)

# Options WebAssembly (Emscripten)
# $(WASM_SDL) active la couche d'émulation SDL 1.2
WASM_CFLAGS   = $(CFLAGS_COMMON) $(WASM_SDL)
WASM_CXXFLAGS = $(CXXFLAGS_COMMON) $(WASM_SDL)
WASM_LIBS     = -O3 $(WASM_SDL) -sASYNCIFY -sALLOW_MEMORY_GROWTH=1 -lidbfs.js --js-library time.js --js-library library.js  

# Regles principales
all: host arm

host: host_$(EXEC)
arm: arm_$(EXEC)
wasm: wasm_$(EXEC).js

# Linker Host
host_$(EXEC): $(HOST_OBJS)
	$(CXX_HOST) $^ -o $@ $(HOST_LIBS)

# Linker ARM
arm_$(EXEC): $(ARM_OBJS)
	$(CXX_ARM) $^ -o $@ $(ARM_LIBS)

# Linker WebAssembly
wasm_$(EXEC).js: $(WASM_OBJS)
	$(EMCXX) $^ -o $@ $(WASM_LIBS)

# --- Compilation Host (PC) ---
$(HOST_DIR)/%.o: %.c
	@mkdir -p $(HOST_DIR)
	$(CC_HOST) $(HOST_CFLAGS) -c $< -o $@

$(HOST_DIR)/%.o: %.cc
	@mkdir -p $(HOST_DIR)
	$(CXX_HOST) $(HOST_CXXFLAGS) -c $< -o $@

# --- Compilation ARM (HP Prime G2) ---
$(ARM_DIR)/%.o: %.c
	@mkdir -p $(ARM_DIR)
	$(CC_ARM) $(ARM_CFLAGS) -c $< -o $@

$(ARM_DIR)/%.o: %.cc
	@mkdir -p $(ARM_DIR)
	$(CXX_ARM) $(ARM_CXXFLAGS) -c $< -o $@

# --- Compilation WebAssembly (WASM) ---
$(WASM_DIR)/%.o: %.c
	@mkdir -p $(WASM_DIR)
	$(EMCC) $(WASM_CFLAGS) -c $< -o $@

$(WASM_DIR)/%.o: %.cc
	@mkdir -p $(WASM_DIR)
	$(EMCXX) $(WASM_CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(HOST_DIR) $(ARM_DIR) $(WASM_DIR) host_$(EXEC) arm_$(EXEC) wasm_app.js wasm_app.wasm

.PHONY: all host arm wasm clean

# the templates: k_hw.c recompiled when they change
$(HOST_DIR)/k_hw.o $(ARM_DIR)/k_hw.o $(WASM_DIR)/k_hw.o: k_hw_tpl.h k_hw.h
$(HOST_DIR)/k_csdk.o $(ARM_DIR)/k_csdk.o $(WASM_DIR)/k_csdk.o: k_hw.h k_csdk.h
