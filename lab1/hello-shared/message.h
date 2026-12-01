/*
 * message.h - public interface of libmessage.so
 *
 * This header is the "contract" between the shared library and anything that
 * uses it. main.c includes it so the compiler knows the function's signature;
 * message.c includes it so the compiler checks that the implementation matches
 * the declaration (a mismatch becomes a compile error, not a silent bug).
 *
 * Note: a header only DECLARES. It contains no code, so including it in main.c
 * does NOT copy print_message() into the executable. The real code lives only
 * in libmessage.so and is bound at run time by the dynamic loader.
 */

/* Include guard: stops the contents being processed twice if this header is
 * included more than once in the same translation unit (e.g. via another
 * header). The macro name is arbitrary but should be unique to this file. */
#ifndef MESSAGE_H
#define MESSAGE_H

/*
 * print_message - write "Hello from a shared library!" plus a newline to stdout.
 *
 * (void) in C means "takes no arguments". An empty () in pre-C23 C would mean
 * "unspecified arguments", which disables argument checking, so be explicit.
 */
void print_message(void);

#endif /* MESSAGE_H */
