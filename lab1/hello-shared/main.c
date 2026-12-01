/*
 * main.c - the application ("hello")
 *
 * Its only job is to call print_message() from libmessage.so. It must NOT print
 * the message itself; the text has to come from the shared library.
 */

/* EXIT_SUCCESS is defined in stdlib.h. */
#include <stdlib.h>

/* Gives the compiler the declaration of print_message(). At link time
 * print_message is an UNDEFINED symbol in main.o; ld finds it in libmessage.so
 * (via -L. -lmessage), and records the dependency as NEEDED libmessage.so
 * rather than copying the code in. */
#include "message.h"

int main(void)
{
    /* At run time this call goes through the PLT (Procedure Linkage Table). The
     * dynamic loader (ld-linux-aarch64.so.1) fills in the matching GOT entry
     * with the real address of print_message inside the loaded libmessage.so. */
    print_message();

    /* Return success (0) to the shell. */
    return EXIT_SUCCESS;
}
