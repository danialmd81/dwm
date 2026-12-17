#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common/common.h"
#include "monitor.h"

#define KEYBOARD_SIGNAL 9
#define NOTIFY_ID       "9991"
#define NOTIFY_TIMEOUT  "1200"

static char layouts[XkbNumKbdGroups][64];
static int current_group;

/* Symbol files in the XKB symbols name that are options, not layouts. */
static const char* const non_layouts[] = {
    "pc", "inet", "group", "compose", "level3", "level5", "ctrl", "altwin", "capslock", "terminate",
    "keypad", "srvr_ctrl", "eurosign", "lv3", "nbsp", "japan", "shift", "rupeesign", NULL,
};

static int is_layout(const char* token)
{
  if (!islower((unsigned char)token[0]))
  {
    return 0;
  }

  for (const char* const* name = non_layouts; *name; name++)
  {
    if (strcmp(token, *name) == 0)
    {
      return 0;
    }
  }

  return 1;
}

/* "pc+us+ir:2+inet(evdev)+group(win_space_toggle)" -> {"us", "ir"}, like xkb-switch. */
static void parse_symbols(const char* symbols)
{
  int next_group = 0;

  while (*symbols)
  {
    size_t length = strcspn(symbols, "+");
    char token[64];

    snprintf(token, sizeof(token), "%.*s", (int)length, symbols);
    symbols += length + (symbols[length] == '+');

    char* colon = strchr(token, ':');
    int group = next_group;

    if (colon)
    {
      *colon = '\0';
      group = atoi(colon + 1) - 1;
    }

    token[strcspn(token, "(")] = '\0';

    if (!is_layout(token) || group < 0 || group >= XkbNumKbdGroups || layouts[group][0])
    {
      continue;
    }

    snprintf(layouts[group], sizeof(layouts[group]), "%s", token);
    next_group = group + 1;
  }
}

static void load_layouts(Display* display)
{
  XkbDescPtr keyboard = XkbAllocKeyboard();

  memset(layouts, 0, sizeof(layouts));

  if (!keyboard)
  {
    return;
  }

  if (XkbGetNames(display, XkbSymbolsNameMask | XkbGroupNamesMask, keyboard) == Success && keyboard->names)
  {
    char* symbols = keyboard->names->symbols ? XGetAtomName(display, keyboard->names->symbols) : NULL;

    if (symbols)
    {
      parse_symbols(symbols);
      XFree(symbols);
    }

    /* Fall back to descriptive group names for unresolved groups. */
    for (int i = 0; i < XkbNumKbdGroups; i++)
    {
      Atom atom = keyboard->names->groups[i];
      char* name = !layouts[i][0] && atom != None ? XGetAtomName(display, atom) : NULL;

      if (name)
      {
        snprintf(layouts[i], sizeof(layouts[i]), "%s", name);
        XFree(name);
      }
    }
  }

  XkbFreeKeyboard(keyboard, 0, True);
}

static const char* layout_label(const char* layout)
{
  if (strcmp(layout, "us") == 0)
  {
    return "English (US)";
  }

  if (strcmp(layout, "ir") == 0)
  {
    return "Persian (IR)";
  }

  return layout;
}

static void notify_layout(void)
{
  const char* label = layout_label(layouts[current_group][0] ? layouts[current_group] : "?");

  if (have_command("dunstify"))
  {
    char* argv[] = {"dunstify", "-r", NOTIFY_ID, "-t", NOTIFY_TIMEOUT, "-a", "Keyboard", "Keyboard Layout", (char*)label, NULL};
    spawn_detached(argv);
  }
  else
  {
    char summary[96];

    snprintf(summary, sizeof(summary), "Keyboard Layout: %s", label);

    char* argv[] = {"notify-send", "-t", NOTIFY_TIMEOUT, "-a", "Keyboard", "-h", "string:x-canonical-private-synchronous:kbd-layout", summary, NULL};
    spawn_detached(argv);
  }

  signal_process("dwmblocks", KEYBOARD_SIGNAL);
}

void layout_init(Display* display)
{
  XkbStateRec state;

  load_layouts(display);
  current_group = XkbGetState(display, XkbUseCoreKbd, &state) == Success ? state.group : 0;

  XkbSelectEventDetails(display, XkbUseCoreKbd, XkbStateNotify, XkbAllStateComponentsMask, XkbGroupStateMask);
  XkbSelectEventDetails(display, XkbUseCoreKbd, XkbNamesNotify, XkbAllNamesMask, XkbSymbolsNameMask | XkbGroupNamesMask);
  XkbSelectEvents(display, XkbUseCoreKbd, XkbNewKeyboardNotifyMask, XkbNewKeyboardNotifyMask);
}

void layout_handle(Display* display, const XkbEvent* event)
{
  switch (event->any.xkb_type)
  {
  case XkbStateNotify:
    if ((event->state.changed & XkbGroupStateMask) && event->state.group != current_group && event->state.group < XkbNumKbdGroups)
    {
      current_group = event->state.group;
      notify_layout();
    }
    break;

  case XkbNamesNotify:
  case XkbNewKeyboardNotify:
    load_layouts(display);
    break;

  default:
    break;
  }
}
