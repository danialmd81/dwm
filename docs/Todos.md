# 

##

- [x] dwm alt tab start not include hidden item in its process and this cause that when a hidden item is in the list alt tab not behave normally. without changing hidden state of entry until i use config.h super + h shortcut.
  - done: Alt-Tab lists hidden windows after shown ones (drawn in the hidden colours) and selecting one leaves it hidden until Super+h; dwm builds cleanly (not tested in a live session).

- [x] add a notify toast for battery script for right mouse button click to report charging or decharging state and other things.
  - done: sb-battery right click (or `notify` arg) sends a notify-send toast with status, charge, time estimate, power draw, cycles and health; syntax-checked and run once, not tested via a live bar click.

- [x] make clock block to update with the time minute change instead of polling time with interval. make decision with performance optimization.
  - done: dwm-monitor arms a minute-aligned CLOCK_REALTIME timerfd (re-armed on clock jumps) in its poll loop and signals dwmblocks block 1, whose interval is now 0; builds cleanly, not tested in a live session.
