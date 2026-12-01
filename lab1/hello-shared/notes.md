# Lab 1 notes: cross-compiled app + shared library (Raspberry Pi 5, AArch64)

## Toolchain

- Host: Ubuntu 26.04 LTS, x86_64 (native install)
- Target: Raspberry Pi 5 (BCM2712), Cortex-A76, 64-bit (aarch64) userspace
- Cross compiler: `aarch64-linux-gnu-gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0`
- Packages: `gcc-aarch64-linux-gnu`, `g++-aarch64-linux-gnu`,
  `binutils-aarch64-linux-gnu`, `gdb-multiarch`
- Selected with `CROSS_COMPILE=aarch64-linux-gnu-` (the Makefile uses
  `CROSS_COMPILE ?=`, so the environment or command line can override it)

## Build command

From the `hello-shared/` directory:

    export CROSS_COMPILE=aarch64-linux-gnu-
    make clean && make

### What commands.txt does

Running `commands.txt` executes the full set of build instructions for cleaning a project, then making it.
The clean-build log is in `build.log` and it ends with `Build exit status: 0`, which indicates a successful build.

### What the four commands in build.log do

1. `aarch64-linux-gnu-gcc -MMD -MP -mcpu=cortex-a76 -O2 -Wall -Wextra -g -c main.c -o main.o`
   - a) Compiles the main application into an ARM 64-bit object file.
   - b) The `print_message()` call is an UND reference.
   - c) The `-MMD -MP` flag causes a write of `main.d`. This says that `main.o` depends on `message.h`.

2. `aarch64-linux-gnu-gcc -MMD -MP -mcpu=cortex-a76 -O2 -Wall -Wextra -g -fPIC -c message.c -o message.o`
   - a) The `-fPIC` flag causes the creation of position-independent code by the compiler.
   - b) The source object is created as a PIC object file.

3. `aarch64-linux-gnu-gcc -mcpu=cortex-a76 -O2 -Wall -Wextra -g -shared -Wl,-soname,libmessage.so -Wl,--no-undefined message.o -o libmessage.so`
   - a) Causes the PIC object created in step 2 to be linked into a shared library.
   - b) The name that the library will be linked against (`-soname`) is saved as `SONAME [libmessage.so]`.
   - c) For safety, the Linker flag `--no-undefined` will make the build fail if a symbol cannot be found.

4. `aarch64-linux-gnu-gcc -mcpu=cortex-a76 -O2 -Wall -Wextra -g main.o -L. -lmessage -Wl,--enable-new-dtags -Wl,-rpath,'$ORIGIN' -o hello`
   - a) Links the executable:
     - The `-L` flag tells the linker to search for libraries in the local directory.
     - The `-lmessage` informs the linker which library to link against (the message file) which is the `libmessage.so` library.
     - The `-Wl,-rpath,'$ORIGIN'` tells the linker to store the literal `$ORIGIN` inside `hello`. Then the loader uses `$ORIGIN` to locate the directory `hello` is in, and it also finds the shared library `libmessage.so` there and is able to load it.

### Why `$ORIGIN` rather than `LD_LIBRARY_PATH`

Use `$ORIGIN` because it provides a relative path to the executable directory, in place of `LD_LIBRARY_PATH`, which provides a static location.
If the executable location moves, then using `LD_LIBRARY_PATH` breaks the linkage and the project fails.

### Build time vs run time (two separate steps)

At build time, the linker attempts to resolve all required files and library references guided by the `-L` flag (tells the linker to scan locally for libraries) and it finds message using `-lmessage`, and remembers any NEEDED dependencies.
At run time, the loader attempts to resolve any NEEDED references using RUNPATH.

## Key verification results (current Pi 5 build)

Verification: the program compiled and linked dynamically. Real verification can only be proved by copying the `libmessage.so` library and hello files to a Pi 5 and running it there, to make sure the library function for `print_message` can be resolved at run time.

### Why `puts` and not `printf`

The compiler detected that no dynamic `%` variables were present in the print statement and it ends in \n, so the more optimised `puts()` function was used in place of the far more resource-hungry `printf()` library function.

## Part 2: Position-independent code

**Question:** Which compiler option produces position-independent code, and why is it used for shared-library objects?

**Answer:** The `-fPIC` compiler option produces position-independent code. It is needed for shared libraries because they won't know at what address they will be loaded during run-time usage.

## Part 3: Compiling on the PC vs running on the PC

**Question:** Why does successfully compiling on your Linux PC not imply that the resulting program can run on that PC?

**Answer:** A successful compilation on a PC does not mean the executable will run on that PC, because a cross compiler produces machine code for a different CPU: for example an ARM 64-bit CPU rather than an x86_64 CPU.
Running ./hello on my Linux x86_64 PC produces this error message:  bash: ./hello: cannot execute binary file: Exec format error


## Part 4: Inspect the dynamic linkage

### a) Which NEEDED entry in `hello` records its dependency on your library?

**Answer:** Use this command:

```
$ aarch64-linux-gnu-readelf -d hello | grep NEEDED
 0x0000000000000001 (NEEDED)             Shared library: [libmessage.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
```

This command extracts the dynamic library entries the program needs to run. In this case it needs the standard `libc.so.6` library and my library `libmessage.so`.

### b) Where is `print_message` undefined, and where is it defined?

**Answer:** Run this command to inspect symbols in ELF or library files: `aarch64-linux-gnu-readelf --dyn-syms -W <file>`

1. In `hello`:

   ```
   $ aarch64-linux-gnu-readelf --dyn-syms -W hello
        6: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND print_message
   ```

2. In `libmessage.so`:

   ```
   $ aarch64-linux-gnu-readelf --dyn-syms -W libmessage.so
        8: 0000000000000620    12 FUNC    GLOBAL DEFAULT   11 print_message
   ```

This proves the `print_message` function was not compiled into the ELF file `hello`, but was compiled into the shared library `libmessage.so`.

### c) Which library supplies the C output routine used by `message.c`?

**Answer:** The standard C library `libc.so.6` supplies the `puts` function, as can be proved using these two commands to inspect the libraries:

1. ```
   $ aarch64-linux-gnu-readelf --dyn-syms -W libmessage.so | grep puts
        6: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND puts@GLIBC_2.17 (2)
   ```

2. ```
   $ aarch64-linux-gnu-readelf -d libmessage.so | grep NEEDED
    0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
   ```

### d) How will the runtime dynamic loader find `libmessage.so` after the two files are copied to another machine?

**Answer:** Through `RUNPATH [$ORIGIN]`, which is stored inside `hello`. The loader recognises `$ORIGIN` as the location of `hello`, and it finds `libmessage.so` in the same directory.

```
$ aarch64-linux-gnu-readelf -d hello | grep RUNPATH
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN]
```

### Why use `$ORIGIN` and not `LD_LIBRARY_PATH`?

**Answer:** Using `LD_LIBRARY_PATH` requires it to be set locally in a shell, but `$ORIGIN` is always relative to the executable's directory, and is placed internally into `hello`, so it travels with the ELF executable.

## Problems solved

Initially I had no idea how to do this lab, and had to delve into Linux Technical Books, google questions, use Claude AI, and use the Linux man pages to get ideas on which commands to use.
Initially my environment failed to build and I had to figure out which flags to use with the aarch64-linux-gnu-readelf command to get more information from the hello ELF file and library files.


## Optional: run it on ARM64 hardware (Raspberry Pi 5)

I will try this out when I get my Pi 5 working!

All I need to do is copy the `hello` and `libmessage.so` files into the same directory and then execute:

```
./hello
```
