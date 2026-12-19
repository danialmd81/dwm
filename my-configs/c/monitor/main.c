#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common/common.h"
#include "monitor.h"

int main(void)
{
  acquire_single_instance("dwm-monitor");

  /* Notification helpers are detached; never leave zombies behind. */
  struct sigaction action = {0};
  action.sa_handler = SIG_IGN;
  action.sa_flags = SA_NOCLDWAIT;
  sigemptyset(&action.sa_mask);
  sigaction(SIGCHLD, &action, NULL);

  int event_base;
  int error_base;
  int major = XkbMajorVersion;
  int minor = XkbMinorVersion;
  int reason;

  Display* display = XkbOpenDisplay(NULL, &event_base, &error_base, &major, &minor, &reason);

  if (!display)
  {
    fprintf(stderr, "dwm-monitor: cannot open X display with XKB (reason %d)\n", reason);
    return EXIT_FAILURE;
  }

  locks_init(display);
  layout_init(display);
  XFlush(display);

  struct pollfd fds[3] = {
    {.fd = ConnectionNumber(display), .events = POLLIN},
    {.fd = fan_init(), .events = POLLPRI},
  };
  fds[2] = (struct pollfd){.fd = clock_init(), .events = POLLIN};

  /* Drop missing optional fds (negative fds are ignored by poll). */
  nfds_t count = 3;

  for (;;)
  {
    /* Drain Xlib's queue first: buffered events don't make the socket readable. */
    while (XPending(display))
    {
      XkbEvent event;

      XNextEvent(display, &event.core);

      if (event.type == event_base)
      {
        locks_handle(&event);
        layout_handle(display, &event);
      }
    }

    if (poll(fds, count, -1) == -1)
    {
      if (errno == EINTR)
      {
        continue;
      }

      perror("dwm-monitor: poll");
      return EXIT_FAILURE;
    }

    if (fds[1].revents & (POLLPRI | POLLERR))
    {
      fan_handle();
    }

    if (fds[2].revents & POLLIN)
    {
      clock_handle();
    }
  }
}
