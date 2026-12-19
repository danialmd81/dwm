#ifndef MONITOR_H
#define MONITOR_H

#include <X11/XKBlib.h>
#include <X11/Xlib.h>

/* Caps Lock / Num Lock indicator notifications (+ Num Lock state file). */
void locks_init(Display* display);
void locks_handle(const XkbEvent* event);

/* Keyboard layout (XKB group) notifications + dwmblocks refresh. */
void layout_init(Display* display);
void layout_handle(Display* display, const XkbEvent* event);

/* ACPI platform profile (fan mode). fan_init returns a pollable fd or -1. */
int fan_init(void);
void fan_handle(void);

/* Minute-aligned clock tick: signals the dwmblocks clock block. */
int clock_init(void);
void clock_handle(void);

#endif
