# Makefile - Lab 1: cross-compiled executable + shared library (AArch64)
#
# Usage:
#   make                                       # build hello and libmessage.so
#   make CROSS_COMPILE=aarch64-linux-gnu-      # pick the toolchain on the command line
#   CROSS_COMPILE=aarch64-linux-gnu- make      # ...or from the environment
#   make clean                                 # remove build outputs (safe to run twice)
#
# No recipe line starts with '@', so make echoes every command and build.log
# shows exactly what was run.

# ---------------------------------------------------------------------------
# Toolchain selection
# ---------------------------------------------------------------------------

# sets Arch64 cross prefix for the ARM 64 bit tool chain
CROSS_COMPILE ?= aarch64-linux-gnu-

# set C compile tools as gcc
CC = $(CROSS_COMPILE)gcc

# ---------------------------------------------------------------------------
# Flags
# ---------------------------------------------------------------------------

# -mcpu=cortex-a76 : tune and select instructions for the Raspberry Pi 5's CPU
#                    (BCM2712, Arm Cortex-A76, Armv8.2-A). Note: code built for
#                    the A76 may use Armv8.2 instructions a Pi 4 (A72, Armv8.0)
#                    does not have, so these binaries target the Pi 5 only.
# -O2              : optimise (this is also what turns printf("...\n") into puts)
# -Wall -Wextra    : turn on most useful warnings
# -g               : keep debug info for gdb-multiarch (does not affect linking)
CFLAGS ?= -mcpu=cortex-a76 -O2 -Wall -Wextra -g

# Preprocessor flags for automatic header dependency tracking:
# -MMD : while compiling X.c, also write X.d listing the user headers it
#        includes (e.g. message.h), so editing message.h rebuilds the objects
# -MP  : add an empty phony target for each header, so deleting or renaming a
#        header does not break the build with "No rule to make target"
CPPFLAGS += -MMD -MP

# Flags used only when compiling objects that go into the shared library.
# -fPIC: position-independent code. The library may be mapped at any address
# in any process, so its code must not contain absolute addresses that would
# need patching. Data and functions are reached through the GOT/PLT instead.
LIB_CFLAGS = -fPIC

# Linker flags for the shared library:
# -shared                    : produce a shared object (ET_DYN) instead of an executable
# -Wl,-soname,libmessage.so  : record DT_SONAME; executables linked against this
#                              library copy this name into their NEEDED entry
# -Wl,--no-undefined         : fail at link time if the library uses a symbol that
#                              none of its own dependencies (here libc) provides
LIB_LDFLAGS = -shared -Wl,-soname,$(LIB) -Wl,--no-undefined

# Run-time library search path for the executable.
#
# Quoting, layer by layer:
#   make  : '$$' is make's escape for a literal '$', so make passes on '$ORIGIN'
#   shell : single quotes stop the shell expanding $ORIGIN as a variable
#   ld    : gets the literal string $ORIGIN, which the dynamic loader replaces at
#           run time with the directory that holds the executable
#
# --enable-new-dtags makes ld write DT_RUNPATH (the modern tag) rather than the
# legacy DT_RPATH. Recent binutils already does this by default; being explicit
# documents the intent and makes readelf -d output predictable.
#
# The result: hello finds libmessage.so in its own directory without baking an
# absolute host path into the binary and without needing LD_LIBRARY_PATH.
APP_RPATH = -Wl,--enable-new-dtags -Wl,-rpath,'$$ORIGIN'

# Libraries for the app at BUILD time:
# -L.        : also search the current directory for libraries at link time
# -lmessage  : link against libmessage.so (ld turns -lNAME into libNAME.so)
# These affect LINK time only; the run-time search path comes from APP_RPATH.
APP_LDLIBS = -L. -lmessage

# ---------------------------------------------------------------------------
# File names
# ---------------------------------------------------------------------------
APP  = hello
LIB  = libmessage.so
OBJS = main.o message.o
# main.d message.d, written by -MMD. (Comment kept on its own line: an inline
# '#' after a value leaves the spaces before it inside the variable.)
DEPS = $(OBJS:.o=.d)

# ---------------------------------------------------------------------------
# Targets
# ---------------------------------------------------------------------------

# 'all' and 'clean' are not files; .PHONY makes them run even if a file with
# that name exists.
.PHONY: all clean

# Default target (the first one in the file): build BOTH outputs.
all: $(APP) $(LIB)

# --- Shared library -------------------------------------------------------

# Compile message.c into a position-independent object.
# $< = first prerequisite (message.c), $@ = target (message.o)
message.o: message.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_CFLAGS) -c $< -o $@

# Link the PIC object into the shared library.
# $^ = all prerequisites (message.o)
$(LIB): message.o
	$(CC) $(CFLAGS) $(LIB_LDFLAGS) $^ -o $@

# --- Application ----------------------------------------------------------

# Compile main.c. No -fPIC is needed: this is the executable, not the library.
# (Ubuntu's gcc builds PIE executables by default, so it is still relocatable.)
main.o: main.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Link the executable against the library BY NAME.
# Only main.o is passed as an object; message.c/message.o is deliberately NOT
# linked in, so print_message stays UND in hello and comes from libmessage.so.
# $(LIB) is a prerequisite so the library exists before ld goes looking for it,
# and hello is relinked if the library is rebuilt.
$(APP): main.o $(LIB)
	$(CC) $(CFLAGS) main.o $(APP_LDLIBS) $(APP_RPATH) -o $@

# --- Housekeeping ---------------------------------------------------------

# rm -f exits successfully even when the files don't exist, so 'make clean'
# works on an already-clean tree.
clean:
	rm -f $(APP) $(LIB) $(OBJS) $(DEPS)

# Pull in the dependency files written by -MMD (e.g. "main.o: main.c message.h").
# The leading '-' means: don't fail if they don't exist yet (first build / after clean).
-include $(DEPS)
