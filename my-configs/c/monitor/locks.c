#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../common/common.h"
#include "monitor.h"

typedef struct
{
  const char* name;
  const char* tag;
  int index;
  int on;
} Indicator;

static Indicator caps = {"Caps Lock", "string:x-canonical-private-synchronous:caps", -1, 0};
static Indicator num = {"Num Lock", "string:x-canonical-private-synchronous:num", -1, 0};
static char state_file[PATH_MAX];

static void make_directories(char* path)
{
  for (char* p = path + 1; *p; p++)
  {
    if (*p == '/')
    {
      *p = '\0';
      mkdir(path, 0700);
      *p = '/';
    }
  }

  if (mkdir(path, 0700) == -1 && errno != EEXIST)
  {
    perror("dwm-monitor: mkdir");
  }
}

static void setup_state_file(void)
{
  const char* state_home = getenv("XDG_STATE_HOME");
  const char* home = getenv("HOME");
  char directory[PATH_MAX];
  int length;

  if (state_home && state_home[0] == '/')
  {
    length = snprintf(directory, sizeof(directory), "%s", state_home);
  }
  else if (home && home[0] == '/')
  {
    length = snprintf(directory, sizeof(directory), "%s/.local/state", home);
  }
  else
  {
    return;
  }

  if (length >= (int)sizeof(directory))
  {
    return;
  }

  make_directories(directory);

  if (snprintf(state_file, sizeof(state_file), "%s/numlock_state", directory) >= (int)sizeof(state_file))
  {
    state_file[0] = '\0';
  }
}

static void save_numlock_state(int on)
{
  if (state_file[0])
  {
    write_text(state_file, on ? "on\n" : "off\n");
  }
}

static int indicator_index(Display* display, const char* name)
{
  int index = -1;

  if (!XkbGetNamedIndicator(display, XInternAtom(display, name, False), &index, NULL, NULL, NULL) || index < 0 || index >= 32)
  {
    fprintf(stderr, "dwm-monitor: XKB indicator not found: %s\n", name);
    return -1;
  }

  return index;
}

static void update(Indicator* indicator, unsigned int changed, unsigned int state)
{
  if (indicator->index < 0 || !(changed & (1u << indicator->index)))
  {
    return;
  }

  int on = (state & (1u << indicator->index)) != 0;

  if (on == indicator->on)
  {
    return;
  }

  indicator->on = on;

  if (indicator == &num)
  {
    save_numlock_state(on);
  }

  char* argv[] = {"notify-send", "-h", (char*)indicator->tag, "-u", "low", "-t", "1000", (char*)indicator->name, on ? "ON" : "OFF", NULL};
  spawn_detached(argv);
}

void locks_init(Display* display)
{
  unsigned int state = 0;

  setup_state_file();
  caps.index = indicator_index(display, caps.name);
  num.index = indicator_index(display, num.name);

  if (XkbGetIndicatorState(display, XkbUseCoreKbd, &state) == Success)
  {
    caps.on = caps.index >= 0 && (state & (1u << caps.index));
    num.on = num.index >= 0 && (state & (1u << num.index));
  }

  /* Record the initial Num Lock state without a notification. */
  save_numlock_state(num.on);
  XkbSelectEvents(display, XkbUseCoreKbd, XkbIndicatorStateNotifyMask, XkbIndicatorStateNotifyMask);
}

void locks_handle(const XkbEvent* event)
{
  if (event->any.xkb_type != XkbIndicatorStateNotify)
  {
    return;
  }

  update(&caps, event->indicators.changed, event->indicators.state);
  update(&num, event->indicators.changed, event->indicators.state);
}
