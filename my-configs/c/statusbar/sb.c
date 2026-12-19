#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common/common.h"
#include "blocks.h"

/*
 * Multi-call status block binary: installed once as `sb` and symlinked as
 * sb-cpu, sb-memory, ... The block is chosen by the invoked name, or by the
 * first argument when run as `sb <block> [toggle]`.
 */
static const struct
{
  const char* name;
  int (*run)(const BlockArgs*);
} blocks[] = {
  {"clock", block_clock},
  {"cpu", block_cpu},
  {"memory", block_memory},
  {"netspeed", block_netspeed},
};

int main(int argc, char* argv[])
{
  const char* name = strrchr(argv[0], '/');
  int next = 1;

  name = name ? name + 1 : argv[0];

  if (strncmp(name, "sb-", 3) == 0)
  {
    name += 3;
  }
  else if (argc > 1)
  {
    name = argv[next++];
  }

  BlockArgs args = {
    .toggle = argc > next && strcmp(argv[next], "toggle") == 0,
    .button = click_button(),
  };

  for (size_t i = 0; i < sizeof(blocks) / sizeof(blocks[0]); i++)
  {
    if (strcmp(name, blocks[i].name) == 0)
    {
      return blocks[i].run(&args);
    }
  }

  fprintf(stderr, "usage: sb <clock|cpu|memory|netspeed> [toggle]  (or run via an sb-<block> symlink)\n");
  return EXIT_FAILURE;
}

int mode_read(const ModeCycle* modes)
{
  char mode[32];

  if (read_line(modes->file, mode, sizeof(mode)) == 0)
  {
    for (size_t i = 0; i < modes->count; i++)
    {
      if (strcmp(mode, modes->names[i]) == 0)
      {
        return (int)i;
      }
    }
  }

  return 0;
}

void mode_cycle(const ModeCycle* modes)
{
  char text[40];

  snprintf(text, sizeof(text), "%s\n", modes->names[((size_t)mode_read(modes) + 1) % modes->count]);
  write_text(modes->file, text);
  signal_process("dwmblocks", modes->signal);
}

void spawn_process_monitor(const char* btop_page, const char* htop_sort)
{
  if (have_command("btop"))
  {
    char* argv[] = {"tilix", "-e", "btop", "-p", (char*)btop_page, NULL};
    spawn_detached(argv);
  }
  else if (have_command("htop"))
  {
    char* argv[] = {"tilix", "-e", "htop", "-s", (char*)htop_sort, NULL};
    spawn_detached(argv);
  }
  else if (have_command("top"))
  {
    char* argv[] = {"tilix", "-e", "top", NULL};
    spawn_detached(argv);
  }
}

void notify_top_processes(const char* column, const char* title)
{
  char script[512];

  snprintf(
      script,
      sizeof(script),
      "hogs=$(ps -eo comm,%s --sort=-%s | sed -n '2,6p' | awk '{printf \"%%-15s %%s%%%%\\n\", $1, $2}');"
      "notify-send '%s' \"<font family='monospace'>$hogs</font>\"",
      column,
      column,
      title
  );

  char* argv[] = {"sh", "-c", script, NULL};
  spawn_detached(argv);
}
