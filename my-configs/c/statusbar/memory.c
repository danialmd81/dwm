#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "blocks.h"

#define ICON ""

static const char* const mode_names[] = {"percent", "used", "avail"};
static const ModeCycle modes = {"/tmp/dwmblocks_mem_mode", mode_names, 3, 6};

static int read_meminfo(unsigned long long* total, unsigned long long* available)
{
  FILE* file = fopen("/proc/meminfo", "r");
  char line[128];
  int found = 0;

  if (!file)
  {
    return -1;
  }

  while (found != 3 && fgets(line, sizeof(line), file))
  {
    if (sscanf(line, "MemTotal: %llu", total) == 1)
    {
      found |= 1;
    }
    else if (sscanf(line, "MemAvailable: %llu", available) == 1)
    {
      found |= 2;
    }
  }

  fclose(file);
  return found == 3 ? 0 : -1;
}

int block_memory(const BlockArgs* args)
{
  switch (args->button)
  {
  case 1:
    mode_cycle(&modes);
    break;
  case 2:
    spawn_process_monitor("2", "PERCENT_MEM");
    break;
  case 3:
    notify_top_processes("%mem", "Top Memory Processes");
    break;
  default:
    break;
  }

  if (args->toggle)
  {
    mode_cycle(&modes);
  }

  unsigned long long total;
  unsigned long long available;

  if (read_meminfo(&total, &available) != 0 || total == 0)
  {
    printf("%s N/A\n", ICON);
    return EXIT_SUCCESS;
  }

  unsigned long long used = total - available;

  switch (mode_read(&modes))
  {
  case 1:
    printf("%s %.1fG\n", ICON, (double)used / 1048576.0);
    break;
  case 2:
    printf("%s %.1fG\n", ICON, (double)available / 1048576.0);
    break;
  default:
    printf("%s %llu%%\n", ICON, 100 * used / total);
    break;
  }

  return EXIT_SUCCESS;
}
