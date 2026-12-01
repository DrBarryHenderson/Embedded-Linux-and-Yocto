/*
 * message.c - implementation of libmessage.so
 *
 * This file is compiled ONLY into the shared library (with -fPIC, then linked
 * with -shared). It must never be compiled or linked into the executable.
 */

/* stdio.h declares printf(). The actual printf/puts code is in the C library
 * (libc.so.6 on the target); libmessage.so will record a NEEDED entry for it. */
#include <stdio.h>

/* Include our own header so the compiler checks that this definition matches
 * the declaration that users of the library see. */
#include "message.h"

/*
 * print_message() has external linkage (no 'static'), and that is what puts it
 * in libmessage.so's dynamic symbol table (readelf --dyn-syms shows it as
 * FUNC GLOBAL DEFAULT with a real section index, i.e. DEFINED here).
 */
void print_message(void)
{
    /*
     * A constant string with no format specifiers that ends in '\n': at -O1 and
     * above GCC usually rewrites this call as puts("Hello from a shared library!")
     * because puts() appends the newline itself and is cheaper. So the
     * undefined symbol in libmessage.so is likely 'puts', not 'printf'. Check
     * with readelf --dyn-syms rather than assuming.
     */
    printf("Hello from a shared library!\n");
}
