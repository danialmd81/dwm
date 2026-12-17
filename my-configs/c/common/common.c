#define _POSIX_C_SOURCE 200809L

#include "common.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int read_line(const char* path, char* buffer, size_t size)
{
  FILE* file = fopen(path, "r");

  if (!file)
  {
    return -1;
  }

  if (!fgets(buffer, (int)size, file))
  {
    fclose(file);
    return -1;
  }

  fclose(file);
  buffer[strcspn(buffer, "\n")] = '\0';
  return 0;
}

int read_long(const char* path, long long* value)
{
  char buffer[64];
  char* end;

  if (read_line(path, buffer, sizeof(buffer)) != 0)
  {
    return -1;
  }

  errno = 0;
  *value = strtoll(buffer, &end, 10);

  return (errno || end == buffer) ? -1 : 0;
}

int write_text(const char* path, const char* text)
{
  FILE* file = fopen(path, "w");

  if (!file)
  {
    return -1;
  }

  fputs(text, file);
  return fclose(file) == 0 ? 0 : -1;
}

int have_command(const char* name)
{
  const char* path = getenv("PATH");
  char candidate[PATH_MAX];

  if (!path)
  {
    path = "/usr/local/bin:/usr/bin:/bin";
  }

  while (*path)
  {
    size_t length = strcspn(path, ":");

    if (length > 0 && snprintf(candidate, sizeof(candidate), "%.*s/%s", (int)length, path, name) < (int)sizeof(candidate) && access(candidate, X_OK) == 0)
    {
      return 1;
    }

    path += length;

    if (*path == ':')
    {
      path++;
    }
  }

  return 0;
}

int spawn_detached(char* const argv[])
{
  pid_t pid = fork();

  if (pid == -1)
  {
    return -1;
  }

  if (pid == 0)
  {
    signal(SIGCHLD, SIG_DFL);

    if (fork() != 0)
    {
      _exit(0);
    }

    setsid();

    int null = open("/dev/null", O_RDWR);

    if (null != -1)
    {
      dup2(null, STDIN_FILENO);
      dup2(null, STDOUT_FILENO);
      dup2(null, STDERR_FILENO);

      if (null > STDERR_FILENO)
      {
        close(null);
      }
    }

    execvp(argv[0], argv);
    _exit(127);
  }

  /* Fails harmlessly with ECHILD if the caller ignores SIGCHLD. */
  waitpid(pid, NULL, 0);
  return 0;
}

void signal_process(const char* name, int rt_offset)
{
  DIR* proc = opendir("/proc");
  struct dirent* entry;
  uid_t uid = getuid();

  if (!proc)
  {
    return;
  }

  while ((entry = readdir(proc)))
  {
    char path[300];
    char comm[64];
    struct stat info;

    if (!isdigit((unsigned char)entry->d_name[0]))
    {
      continue;
    }

    snprintf(path, sizeof(path), "/proc/%s", entry->d_name);

    if (stat(path, &info) != 0 || info.st_uid != uid)
    {
      continue;
    }

    snprintf(path, sizeof(path), "/proc/%s/comm", entry->d_name);

    if (read_line(path, comm, sizeof(comm)) == 0 && strcmp(comm, name) == 0)
    {
      kill((pid_t)strtol(entry->d_name, NULL, 10), SIGRTMIN + rt_offset);
    }
  }

  closedir(proc);
}

void acquire_single_instance(const char* name)
{
  const char* runtime = getenv("XDG_RUNTIME_DIR");
  char lock_file[PATH_MAX];
  int length;

  if (runtime && runtime[0] == '/')
  {
    length = snprintf(lock_file, sizeof(lock_file), "%s/%s.lock", runtime, name);
  }
  else
  {
    length = snprintf(lock_file, sizeof(lock_file), "/tmp/%s-%lu.lock", name, (unsigned long)getuid());
  }

  if (length >= (int)sizeof(lock_file))
  {
    fprintf(stderr, "Lock file path is too long\n");
    exit(EXIT_FAILURE);
  }

  /* Intentionally kept open: the kernel drops the lock when we exit. */
  int fd = open(lock_file, O_CREAT | O_RDWR | O_CLOEXEC, 0600);

  if (fd == -1)
  {
    perror("open lock file");
    exit(EXIT_FAILURE);
  }

  if (flock(fd, LOCK_EX | LOCK_NB) == -1)
  {
    if (errno == EWOULDBLOCK)
    {
      fprintf(stderr, "%s is already running\n", name);
      exit(EXIT_SUCCESS);
    }

    perror("flock");
    exit(EXIT_FAILURE);
  }
}

uint64_t monotonic_ns(void)
{
  struct timespec now;

  clock_gettime(CLOCK_MONOTONIC, &now);
  return (uint64_t)now.tv_sec * 1000000000u + (uint64_t)now.tv_nsec;
}

int click_button(void)
{
  const char* button = getenv("BUTTON");

  if (!button || !*button)
  {
    button = getenv("BLOCK_BUTTON");
  }

  return button ? atoi(button) : 0;
}
