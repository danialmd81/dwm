#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <stdint.h>

/* Read the first line of a file (without newline). Returns 0 on success. */
int read_line(const char* path, char* buffer, size_t size);

/* Read a single integer from a file. Returns 0 on success. */
int read_long(const char* path, long long* value);

/* Overwrite a file with the given text. Returns 0 on success. */
int write_text(const char* path, const char* text);

/* Return 1 if an executable named `name` exists in $PATH. */
int have_command(const char* name);

/*
 * Run argv[0] in a new session, fully detached (double fork), so the caller
 * never has to reap it. Returns 0 if the fork succeeded.
 */
int spawn_detached(char* const argv[]);

/* Like `pkill -RTMIN+n -x name` limited to the current user. */
void signal_process(const char* name, int rt_offset);

/* Hold an exclusive flock for the lifetime of the process; exits if taken. */
void acquire_single_instance(const char* name);

/* CLOCK_MONOTONIC in nanoseconds. */
uint64_t monotonic_ns(void);

/* Click button passed by dwmblocks ($BUTTON, or $BLOCK_BUTTON), else 0. */
int click_button(void);

#endif
