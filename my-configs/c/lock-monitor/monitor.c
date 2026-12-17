#define _POSIX_C_SOURCE 200809L

#include <X11/XKBlib.h>
#include <X11/Xlib.h>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static char state_file[PATH_MAX];

static void die(const char* message)
{
  perror(message);
  exit(EXIT_FAILURE);
}

static void make_directories(const char* path)
{
  char buffer[PATH_MAX];

  if (snprintf(buffer, sizeof(buffer), "%s", path) >= (int)sizeof(buffer))
  {
    fprintf(stderr, "Directory path is too long\n");
    exit(EXIT_FAILURE);
  }

  for (char* p = buffer + 1; *p; p++)
  {
    if (*p == '/')
    {
      *p = '\0';

      if (mkdir(buffer, 0700) == -1 && errno != EEXIST)
      {
        die("mkdir");
      }

      *p = '/';
    }
  }

  if (mkdir(buffer, 0700) == -1 && errno != EEXIST)
  {
    die("mkdir");
  }
}

static void save_numlock_state(int enabled)
{
  FILE* file = fopen(state_file, "w");

  if (!file)
  {
    perror("fopen state file");
    return;
  }

  fprintf(file, "%s\n", enabled ? "on" : "off");
  fclose(file);
}

static void notify(const char* lock_name, const char* status)
{
  pid_t pid = fork();

  if (pid == -1)
  {
    perror("fork");
    return;
  }

  if (pid == 0)
  {
    const char* hint = strcmp(lock_name, "Caps Lock") == 0 ? "caps" : "num";

    execlp("notify-send", "notify-send", "-h", hint[0] == 'c' ? "string:x-canonical-private-synchronous:caps" : "string:x-canonical-private-synchronous:num", "-u", "low", "-t", "1000", lock_name, status, (char*)NULL);

    _exit(EXIT_FAILURE);
  }
}

static int get_indicator_index(Display* display, const char* name)
{
  Atom atom = XInternAtom(display, name, False);
  int index = -1;

  if (!XkbGetNamedIndicator(display, atom, &index, NULL, NULL, NULL))
  {
    fprintf(stderr, "XKB indicator not found: %s\n", name);
    exit(EXIT_FAILURE);
  }

  if (index < 0 || index >= 32)
  {
    fprintf(stderr, "Invalid indicator index for %s\n", name);
    exit(EXIT_FAILURE);
  }

  return index;
}

static int indicator_is_on(unsigned int state, int index)
{
  return (state & (1u << index)) != 0;
}

static void handle_change(unsigned int state, int index, int* previous, const char* name)
{
  int current = indicator_is_on(state, index);

  if (current == *previous)
  {
    return;
  }

  *previous = current;

  const char* status = current ? "ON" : "OFF";

  if (strcmp(name, "Num Lock") == 0)
  {
    save_numlock_state(current);
  }

  notify(name, status);
}

static void setup_paths(void)
{
  const char* state_home = getenv("XDG_STATE_HOME");
  const char* home = getenv("HOME");

  char directory[PATH_MAX];

  if (state_home && state_home[0] == '/')
  {
    if (snprintf(directory, sizeof(directory), "%s", state_home) >= (int)sizeof(directory))
    {
      fprintf(stderr, "State directory path is too long\n");
      exit(EXIT_FAILURE);
    }
  }
  else
  {
    if (!home || home[0] != '/')
    {
      fprintf(stderr, "HOME is not set correctly\n");
      exit(EXIT_FAILURE);
    }

    if (snprintf(directory, sizeof(directory), "%s/.local/state", home) >= (int)sizeof(directory))
    {
      fprintf(stderr, "State directory path is too long\n");
      exit(EXIT_FAILURE);
    }
  }

  make_directories(directory);

  if (snprintf(state_file, sizeof(state_file), "%s/numlock_state", directory) >= (int)sizeof(state_file))
  {
    fprintf(stderr, "State file path is too long\n");
    exit(EXIT_FAILURE);
  }
}

static void acquire_lock(void)
{
  const char* runtime = getenv("XDG_RUNTIME_DIR");
  char lock_file[PATH_MAX];

  if (runtime && runtime[0] == '/')
  {
    if (snprintf(lock_file, sizeof(lock_file), "%s/monitor-caps-num-lock.lock", runtime) >= (int)sizeof(lock_file))
    {
      fprintf(stderr, "Lock file path is too long\n");
      exit(EXIT_FAILURE);
    }
  }
  else
  {
    if (snprintf(lock_file, sizeof(lock_file), "/tmp/monitor-caps-num-lock-%lu.lock", (unsigned long)getuid()) >= (int)sizeof(lock_file))
    {
      fprintf(stderr, "Lock file path is too long\n");
      exit(EXIT_FAILURE);
    }
  }

  int fd = open(lock_file, O_CREAT | O_RDWR, 0600);

  if (fd == -1)
  {
    die("open lock file");
  }

  if (flock(fd, LOCK_EX | LOCK_NB) == -1)
  {
    if (errno == EWOULDBLOCK)
    {
      fprintf(stderr, "Lock monitor is already running\n");
      exit(EXIT_SUCCESS);
    }

    die("flock");
  }

  /*
   * Keep fd open for the lifetime of the process.
   * The kernel releases the lock when this process exits.
   */
}

int main(void)
{
  setup_paths();
  acquire_lock();

  /*
   * Avoid leaving zombie notification processes behind.
   */
  struct sigaction action = {0};
  action.sa_handler = SIG_IGN;
  action.sa_flags = SA_NOCLDWAIT;
  sigemptyset(&action.sa_mask);
  sigaction(SIGCHLD, &action, NULL);

  Display* display = XOpenDisplay(NULL);

  if (!display)
  {
    fprintf(
        stderr,
        "Cannot connect to X server. "
        "Is this running inside your dwm session?\n"
    );
    return EXIT_FAILURE;
  }

  int opcode;
  int event_base;
  int error_base;
  int major = XkbMajorVersion;
  int minor = XkbMinorVersion;

  if (!XkbQueryExtension(display, &opcode, &event_base, &error_base, &major, &minor))
  {
    fprintf(stderr, "XKB extension is unavailable\n");
    XCloseDisplay(display);
    return EXIT_FAILURE;
  }

  int caps_index = get_indicator_index(display, "Caps Lock");
  int num_index = get_indicator_index(display, "Num Lock");

  unsigned int indicator_state = 0;

  if (XkbGetIndicatorState(display, XkbUseCoreKbd, &indicator_state) != Success)
  {
    fprintf(stderr, "Cannot read keyboard indicator state\n");
    XCloseDisplay(display);
    return EXIT_FAILURE;
  }

  int caps_state = indicator_is_on(indicator_state, caps_index);
  int num_state = indicator_is_on(indicator_state, num_index);

  /*
   * Record initial Num Lock state without showing a notification.
   */
  save_numlock_state(num_state);

  unsigned int mask = XkbIndicatorStateNotifyMask;

  if (!XkbSelectEvents(display, XkbUseCoreKbd, mask, mask))
  {
    fprintf(stderr, "Cannot subscribe to XKB indicator events\n");
    XCloseDisplay(display);
    return EXIT_FAILURE;
  }

  XFlush(display);

  fprintf(stderr, "Lock monitor started. Caps Lock: %s, Num Lock: %s\n", caps_state ? "ON" : "OFF", num_state ? "ON" : "OFF");

  for (;;)
  {
    XkbEvent event;

    XNextEvent(display, &event.core);

    if (event.type != event_base)
    {
      continue;
    }

    if (event.any.xkb_type != XkbIndicatorStateNotify)
    {
      continue;
    }

    unsigned int changed = event.indicators.changed;
    unsigned int state = event.indicators.state;

    if (changed & (1u << caps_index))
    {
      handle_change(state, caps_index, &caps_state, "Caps Lock");
    }

    if (changed & (1u << num_index))
    {
      handle_change(state, num_index, &num_state, "Num Lock");
    }
  }

  XCloseDisplay(display);
  return EXIT_SUCCESS;
}
