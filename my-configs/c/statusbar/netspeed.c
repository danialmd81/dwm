#define _POSIX_C_SOURCE 200809L

#include <inttypes.h>
#include <net/route.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common/common.h"
#include "blocks.h"

#define CACHE_PREFIX "/tmp/netspeed_"

/* Interface of the lowest-metric default route, like `ip route | awk '/default/'`. */
static int default_interface(char* iface, size_t size)
{
  FILE* file = fopen("/proc/net/route", "r");
  char line[256];
  unsigned long best_metric = (unsigned long)-1;
  int found = 0;

  if (!file)
  {
    return -1;
  }

  /* Skip the header. */
  if (!fgets(line, sizeof(line), file))
  {
    fclose(file);
    return -1;
  }

  while (fgets(line, sizeof(line), file))
  {
    char name[64];
    unsigned long destination, gateway, flags, refcnt, use, metric, mask;

    if (sscanf(line, "%63s %lx %lx %lx %lu %lu %lu %lx", name, &destination, &gateway, &flags, &refcnt, &use, &metric, &mask) != 8)
    {
      continue;
    }

    if (destination != 0 || mask != 0 || !(flags & RTF_UP))
    {
      continue;
    }

    if (!found || metric < best_metric)
    {
      snprintf(iface, size, "%s", name);
      best_metric = metric;
      found = 1;
    }
  }

  fclose(file);
  return found ? 0 : -1;
}

/* Fixed 4-character speed from KiB/s (e.g. "  0K", " 12K", "  5M"). */
static void format_speed(char* out, size_t size, unsigned long long kb)
{
  if (kb >= 1024000)
  {
    snprintf(out, size, "%3lluG", kb / 1024000);
  }
  else if (kb >= 1024)
  {
    snprintf(out, size, "%3lluM", kb / 1024);
  }
  else
  {
    snprintf(out, size, "%3lluK", kb);
  }
}

static unsigned long long per_second_kb(long long now, long long old, uint64_t elapsed_ns)
{
  if (now < old || elapsed_ns == 0)
  {
    return 0;
  }

  return (unsigned long long)((double)(now - old) * 1e9 / (double)elapsed_ns / 1024.0);
}

int block_netspeed(const BlockArgs* args)
{
  (void)args;
  char iface[64];
  char path[256];
  char cache[128];
  long long rx_now;
  long long tx_now;

  if (default_interface(iface, sizeof(iface)) != 0)
  {
    puts("");
    return EXIT_SUCCESS;
  }

  snprintf(path, sizeof(path), "/sys/class/net/%s/statistics/rx_bytes", iface);

  if (read_long(path, &rx_now) != 0)
  {
    puts("");
    return EXIT_SUCCESS;
  }

  snprintf(path, sizeof(path), "/sys/class/net/%s/statistics/tx_bytes", iface);

  if (read_long(path, &tx_now) != 0)
  {
    puts("");
    return EXIT_SUCCESS;
  }

  uint64_t now_ns = monotonic_ns();
  long long rx_old;
  long long tx_old;
  uint64_t old_ns;

  snprintf(cache, sizeof(cache), CACHE_PREFIX "%s", iface);

  FILE* file = fopen(cache, "r");
  int fields = file ? fscanf(file, "%lld %lld %" SCNu64, &rx_old, &tx_old, &old_ns) : 0;

  if (file)
  {
    fclose(file);
  }

  if (fields == 3 && now_ns > old_ns)
  {
    char up[16];
    char down[16];
    uint64_t elapsed = now_ns - old_ns;

    format_speed(up, sizeof(up), per_second_kb(tx_now, tx_old, elapsed));
    format_speed(down, sizeof(down), per_second_kb(rx_now, rx_old, elapsed));
    printf("↑ %s|↓ %s\n", up, down);
  }
  else
  {
    puts("↑ ... | ↓ ...");
  }

  char text[96];

  snprintf(text, sizeof(text), "%lld %lld %" PRIu64 "\n", rx_now, tx_now, now_ns);
  write_text(cache, text);
  return EXIT_SUCCESS;
}
