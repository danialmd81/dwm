#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>

#include "../common/common.h"
#include "monitor.h"

#define CLOCK_SIGNAL 1

static int fd = -1;

/* Absolute, minute-aligned timer; CANCEL_ON_SET reports wall-clock jumps (suspend, NTP). */
static int arm(void)
{
  struct timespec now;
  clock_gettime(CLOCK_REALTIME, &now);

  struct itimerspec spec = {
    .it_interval = {.tv_sec = 60},
    .it_value = {.tv_sec = now.tv_sec - now.tv_sec % 60 + 60},
  };

  return timerfd_settime(fd, TFD_TIMER_ABSTIME | TFD_TIMER_CANCEL_ON_SET, &spec, NULL);
}

int clock_init(void)
{
  fd = timerfd_create(CLOCK_REALTIME, TFD_CLOEXEC | TFD_NONBLOCK);

  if (fd != -1 && arm() == -1)
  {
    close(fd);
    fd = -1;
  }

  return fd;
}

void clock_handle(void)
{
  uint64_t expirations;

  if (read(fd, &expirations, sizeof(expirations)) == -1 && errno == ECANCELED)
  {
    arm();
  }

  signal_process("dwmblocks", CLOCK_SIGNAL);
}
