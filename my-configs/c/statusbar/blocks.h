#ifndef BLOCKS_H
#define BLOCKS_H

#include <stddef.h>

/* argv[1] == "toggle" and the dwmblocks click button. */
typedef struct
{
  int toggle;
  int button;
} BlockArgs;

typedef struct
{
  const char* file;
  const char* const* names;
  size_t count;
  int signal;
} ModeCycle;

/* Index of the mode stored in the state file (0 if missing/unknown). */
int mode_read(const ModeCycle* modes);

/* Advance to the next mode and refresh the block via its dwmblocks signal. */
void mode_cycle(const ModeCycle* modes);

/* Open `tilix -e <btop|htop|top ...>`, preferring the first available. */
void spawn_process_monitor(const char* btop_page, const char* htop_sort);

/* Notification listing the top 5 processes sorted by a `ps` column. */
void notify_top_processes(const char* column, const char* title);

int block_clock(const BlockArgs* args);
int block_cpu(const BlockArgs* args);
int block_memory(const BlockArgs* args);
int block_netspeed(const BlockArgs* args);

#endif
