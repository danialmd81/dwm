#define _POSIX_C_SOURCE 200809L

#include <glob.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../common/common.h"
#include "blocks.h"

#define SAMPLE_FILE "/tmp/dwmblocks_cpu_stat"
#define ICON        ""

/* Shorter gaps than this (e.g. a click right after an update) are resampled. */
#define MIN_SAMPLE_NS 250000000ull
#define RESAMPLE_NS   200000000L

typedef struct
{
  unsigned long long busy;
  unsigned long long total;
  uint64_t time_ns;
} CpuSample;

static const char* const mode_names[] = {"usage", "temp", "freq"};
static const ModeCycle modes = {"/tmp/dwmblocks_cpu_mode", mode_names, 3, 7};

static int read_cpu_sample(CpuSample* sample)
{
  unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
  FILE* file = fopen("/proc/stat", "r");

  if (!file)
  {
    return -1;
  }

  int fields = fscanf(file, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal);
  fclose(file);

  if (fields < 4)
  {
    return -1;
  }

  if (fields < 8)
  {
    iowait = irq = softirq = steal = 0;
  }

  /* guest/guest_nice are already counted in user/nice. */
  sample->busy = user + nice + system + irq + softirq + steal;
  sample->total = sample->busy + idle + iowait;
  sample->time_ns = monotonic_ns();
  return 0;
}

static int load_sample(CpuSample* sample)
{
  FILE* file = fopen(SAMPLE_FILE, "r");

  if (!file)
  {
    return -1;
  }

  int fields = fscanf(file, "%llu %llu %" SCNu64, &sample->busy, &sample->total, &sample->time_ns);
  fclose(file);
  return fields == 3 ? 0 : -1;
}

static void save_sample(const CpuSample* sample)
{
  char text[96];

  snprintf(text, sizeof(text), "%llu %llu %" PRIu64 "\n", sample->busy, sample->total, sample->time_ns);
  write_text(SAMPLE_FILE, text);
}

static void print_usage(void)
{
  CpuSample previous;
  CpuSample current;

  if (read_cpu_sample(&current) != 0)
  {
    printf("%s N/A\n", ICON);
    return;
  }

  if (load_sample(&previous) != 0 || current.time_ns < previous.time_ns + MIN_SAMPLE_NS || current.total <= previous.total)
  {
    struct timespec pause = {0, RESAMPLE_NS};

    previous = current;
    nanosleep(&pause, NULL);

    if (read_cpu_sample(&current) != 0)
    {
      printf("%s N/A\n", ICON);
      return;
    }
  }

  save_sample(&current);

  unsigned long long total = current.total - previous.total;
  unsigned long long busy = current.busy - previous.busy;

  if (total == 0)
  {
    printf("%s N/A\n", ICON);
    return;
  }

  printf("%s %llu%%\n", ICON, (busy * 100 + total / 2) / total);
}

static void print_temp(void)
{
  glob_t zones;

  if (glob("/sys/class/thermal/thermal_zone*/temp", 0, NULL, &zones) == 0)
  {
    for (size_t i = 0; i < zones.gl_pathc; i++)
    {
      long long millidegrees;

      if (read_long(zones.gl_pathv[i], &millidegrees) == 0 && millidegrees > 0)
      {
        printf("%s %lld°C\n", ICON, millidegrees / 1000);
        globfree(&zones);
        return;
      }
    }

    globfree(&zones);
  }

  printf("%s N/A\n", ICON);
}

static void print_freq(void)
{
  long long khz;

  if (read_long("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", &khz) == 0)
  {
    printf("%s %.1fGHz\n", ICON, (double)khz / 1000000.0);
  }
  else
  {
    printf("%s N/A\n", ICON);
  }
}

int block_cpu(const BlockArgs* args)
{
  switch (args->button)
  {
  case 1:
    mode_cycle(&modes);
    break;
  case 2:
    spawn_process_monitor("1", "PERCENT_CPU");
    break;
  case 3:
    notify_top_processes("%cpu", "Top CPU Processes");
    break;
  default:
    break;
  }

  if (args->toggle)
  {
    mode_cycle(&modes);
  }

  switch (mode_read(&modes))
  {
  case 1:
    print_temp();
    break;
  case 2:
    print_freq();
    break;
  default:
    print_usage();
    break;
  }

  return EXIT_SUCCESS;
}
