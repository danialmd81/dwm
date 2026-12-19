#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <time.h>

#include "blocks.h"

int block_clock(const BlockArgs* args)
{
  (void)args;

  time_t now = time(NULL);
  struct tm local;
  char text[16];

  /* The C locale keeps AM/PM uppercase. */
  if (!localtime_r(&now, &local) || strftime(text, sizeof(text), "%I:%M %p", &local) == 0)
  {
    return 1;
  }

  puts(text);
  return 0;
}
