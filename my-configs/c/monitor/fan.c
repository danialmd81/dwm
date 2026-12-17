#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../common/common.h"
#include "monitor.h"

#define PROFILE_FILE   "/sys/firmware/acpi/platform_profile"
#define NOTIFY_ID      "9992"
#define NOTIFY_TIMEOUT "1500"

static int fd = -1;
static char previous[32];
static char icon[PATH_MAX];

/* sysfs only re-arms POLLPRI after the attribute is read from offset 0. */
static int read_profile(char* buffer, size_t size)
{
  if (lseek(fd, 0, SEEK_SET) == -1)
  {
    return -1;
  }

  ssize_t length = read(fd, buffer, size - 1);

  if (length <= 0)
  {
    return -1;
  }

  buffer[length] = '\0';
  buffer[strcspn(buffer, "\n")] = '\0';
  return 0;
}

static void find_icon(void)
{
  char exe[PATH_MAX];
  ssize_t length = readlink("/proc/self/exe", exe, sizeof(exe) - 1);

  if (length <= 0)
  {
    return;
  }

  exe[length] = '\0';

  char* slash = strrchr(exe, '/');

  if (slash)
  {
    *slash = '\0';
    if (snprintf(icon, sizeof(icon), "%s/fan.jpg", exe) >= (int)sizeof(icon))
    {
      icon[0] = '\0';
    }
  }
}

static const char* profile_label(const char* profile)
{
  static char unknown[48];

  if (strcmp(profile, "balanced") == 0)
  {
    return "Balanced";
  }

  if (strcmp(profile, "performance") == 0)
  {
    return "Performance";
  }

  if (strcmp(profile, "quiet") == 0)
  {
    return "Quiet";
  }

  snprintf(unknown, sizeof(unknown), "Unknown (%s)", profile);
  return unknown;
}

static void notify_profile(const char* profile)
{
  char body[64];

  snprintf(body, sizeof(body), "New mode: %s", profile_label(profile));

  if (have_command("dunstify"))
  {
    char* argv[] = {"dunstify", "-r", NOTIFY_ID, "-t", NOTIFY_TIMEOUT, "-a", "PowerProfile", "-i", icon, "Fan Boost Mode Changed", body, NULL};
    spawn_detached(argv);
  }
  else
  {
    char* argv[] = {"notify-send", "-t", NOTIFY_TIMEOUT, "-a", "PowerProfile", "-h", "string:x-canonical-private-synchronous:fan_mode", "-i", icon, "Fan Boost Mode Changed", body, NULL};
    spawn_detached(argv);
  }
}

int fan_init(void)
{
  fd = open(PROFILE_FILE, O_RDONLY | O_CLOEXEC);

  if (fd == -1)
  {
    return -1;
  }

  if (read_profile(previous, sizeof(previous)) != 0)
  {
    close(fd);
    fd = -1;
    return -1;
  }

  find_icon();
  return fd;
}

void fan_handle(void)
{
  char current[sizeof(previous)];

  if (read_profile(current, sizeof(current)) != 0 || strcmp(current, previous) == 0)
  {
    return;
  }

  snprintf(previous, sizeof(previous), "%s", current);
  notify_profile(current);
}
