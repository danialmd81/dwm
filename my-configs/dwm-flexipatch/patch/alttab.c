#include <time.h>

#define ALTTAB_GRAB_TRIES 1000

static struct
{
  Monitor* mon;
  Client** clients; /* MRU snapshot of the visible clients on mon */
  Window win;
  int n;    /* number of entries in clients */
  int sel;  /* index of the highlighted entry */
  int top;  /* index of the first visible row */
  int rows; /* number of rows that fit in the popup */
  int w, h; /* popup size */
  int active;
  Client* prev; /* client focused when the switcher opened */
} at;

static int alttabmonisvalid(void)
{
  const Monitor* m;

  for (m = mons; m; m = m->next)
    if (m == at.mon)
      return 1;
  return 0;
}

static int alttabclientisvalid(const Client* c)
{
  const Client* live;

  for (live = at.mon->clients; live; live = live->next)
    if (live == c)
      return c->mon == at.mon && ISVISIBLE(c);
  return 0;
}

/* Drop clients that vanished or became invisible, in place. Returns 1 if anything changed. */
static int alttabprune(void)
{
  Client* selected = at.n ? at.clients[at.sel] : NULL;
  int i, j;

  for (i = j = 0; i < at.n; i++)
    if (alttabclientisvalid(at.clients[i]))
      at.clients[j++] = at.clients[i];

  if (j == at.n)
    return 0;

  at.n = j;
  at.sel = 0;
  for (i = 0; i < at.n; i++)
    if (at.clients[i] == selected)
    {
      at.sel = i;
      break;
    }
  return 1;
}

static void alttabscroll(void)
{
  if (at.sel < at.top)
    at.top = at.sel;
  else if (at.sel >= at.top + at.rows)
    at.top = at.sel - at.rows + 1;
  if (at.top > at.n - at.rows)
    at.top = MAX(at.n - at.rows, 0);
}

static void alttabdrawrow(int i)
{
  int y = (i - at.top) * (int)htabitem;

  /* The highlighted row always uses SchemeSel so it stays readable; unselected hidden rows are dimmed. */
  if (i == at.sel)
    drw_setscheme(drw, scheme[SchemeSel]);
  else
    drw_setscheme(drw, scheme[HIDDEN(at.clients[i]) ? SchemeHidNorm : SchemeNorm]);
  drw_text(drw, 0, y, at.w, htabitem, lrpad / 2, at.clients[i]->name, 0, 0);
  XCopyArea(dpy, drw->drawable, at.win, drw->gc, 0, y, at.w, htabitem, 0, y);
}

static void alttabdrawall(void)
{
  int i, end = MIN(at.top + at.rows, at.n);

  if (!at.win)
    return;
  for (i = at.top; i < end; i++)
    alttabdrawrow(i);
  XFlush(dpy);
}

/* Make the highlighted entry the monitor selection and refresh everything that shows it. */
static void alttabsync(void)
{
  if (!at.n)
    return;
  at.mon->sel = at.clients[at.sel];
  drawbar(at.mon);
}

/* Compute popup geometry for the current number of entries. */
static void alttabgeom(int* x, int* y)
{
  Monitor* m = at.mon;

  at.w = MIN((int)maxwtab, m->mw);
  at.rows = MAX(MIN(at.n, m->mh / (int)htabitem), 1);
  at.h = at.rows * htabitem;

  *x = m->mx;
  *y = m->my;
  if (tabposx == 1)
    *x += (m->mw - at.w) / 2;
  else if (tabposx == 2)
    *x += m->mw - at.w;
  if (tabposy == 1)
    *y += (m->mh - at.h) / 2;
  else if (tabposy == 2)
    *y += m->mh - at.h;
}

static void alttabcreatewin(void)
{
  XSetWindowAttributes wa = {
    .override_redirect = True,
    .background_pixmap = ParentRelative,
    .event_mask = ExposureMask,
  };
  int x, y;

  alttabgeom(&x, &y);
  at.win = XCreateWindow(dpy, root, x, y, at.w, at.h, 2, DefaultDepth(dpy, screen), CopyFromParent, DefaultVisual(dpy, screen), CWOverrideRedirect | CWBackPixmap | CWEventMask, &wa);
  XDefineCursor(dpy, at.win, cursor[CurNormal]->cursor);
  XMapRaised(dpy, at.win);
}

static void alttabrelayout(void)
{
  int x, y;

  alttabgeom(&x, &y);
  XMoveResizeWindow(dpy, at.win, x, y, at.w, at.h);
  alttabscroll();
  alttabdrawall();
}

static void alttabstep(int dir)
{
  int prev = at.sel, prevtop = at.top;

  if (at.n < 2)
    return;

  at.sel = (at.sel + dir + at.n) % at.n;
  alttabscroll();
  alttabsync();

  if (at.top != prevtop)
    alttabdrawall();
  else
  {
    alttabdrawrow(prev);
    alttabdrawrow(at.sel);
    XFlush(dpy);
  }
}

static int alttabsnapshot(Monitor* m)
{
  Client* c;
  int n = 0;

  for (c = m->stack; c; c = c->snext)
    if (ISVISIBLE(c))
      n++;
  if (!n)
    return 0;

  at.clients = ecalloc(n, sizeof(*at.clients));
  for (c = m->stack; c; c = c->snext)
    if (ISVISIBLE(c))
      at.clients[at.n++] = c;
  return 1;
}

static int alttabgrab(void)
{
  struct timespec ts = {.tv_sec = 0, .tv_nsec = 1000000};
  int i;

  for (i = 0; i < ALTTAB_GRAB_TRIES; i++)
  {
    if (XGrabKeyboard(dpy, root, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess)
      return 1;
    nanosleep(&ts, NULL);
  }
  return 0;
}

/* Events that would move focus/selection behind our back while the switcher is open. */
static int alttabignored(int type)
{
  switch (type)
  {
  case ButtonPress:
  case ButtonRelease:
  case EnterNotify:
  case LeaveNotify:
  case MotionNotify:
  case FocusIn:
  case FocusOut:
    return 1;
  }
  return 0;
}

static void alttabloop(void)
{
  XEvent ev;

  for (;;)
  {
    XNextEvent(dpy, &ev);

    if (ev.type == KeyRelease)
    {
      if (ev.xkey.keycode == tabmodkey)
        return;
      continue;
    }
    if (ev.type == KeyPress)
    {
      if (ev.xkey.keycode == tabcyclekey)
        alttabstep(ev.xkey.state & ShiftMask ? -1 : 1);
      continue;
    }
    if (ev.type == Expose && ev.xexpose.window == at.win)
    {
      if (ev.xexpose.count == 0)
        alttabdrawall();
      continue;
    }
    if (alttabignored(ev.type) || !handler[ev.type])
      continue;

    handler[ev.type](&ev);

    if (!running || !alttabmonisvalid())
      return;
    if (alttabprune())
    {
      if (!at.n)
        return;
      alttabrelayout();
    }
    else if (ev.type == PropertyNotify && ev.xproperty.window != root)
      alttabdrawall();
    else if (ev.type == MapRequest)
      XRaiseWindow(dpy, at.win);

    /* Handlers such as unmanage() or focus() may have reset the selection. */
    if (at.mon->sel != at.clients[at.sel])
      alttabsync();
  }
}

void alttabend(void)
{
  Monitor* m = at.mon;
  Client *c = NULL, *prev = NULL;

  if (!at.active)
    return;

  if (alttabmonisvalid())
  {
    alttabprune();
    if (at.n)
      c = at.clients[at.sel];
    prev = at.prev;
  }
  else
    m = selmon;

  free(at.clients);
  if (at.win)
  {
    XUnmapWindow(dpy, at.win);
    XDestroyWindow(dpy, at.win);
  }
  memset(&at, 0, sizeof(at));

  if (c && HIDDEN(c))
  {
    /* Select it without mapping it; Super+h (showhideclient) restores it. */
    for (Client* t = m->clients; prev && t; t = t->next)
      if (t == prev)
      {
        if (prev != c)
          unfocus(prev, 0, NULL);
        break;
      }
    detachstack(c);
    attachstack(c);
    XSetInputFocus(dpy, root, RevertToPointerRoot, CurrentTime);
    XDeleteProperty(dpy, root, netatom[NetActiveWindow]);
    m->sel = c;
    drawbars();
  }
  else
    focus(c);
  restack(m);
}

void alttabstart(const Arg* arg)
{
  int dir = arg && arg->i < 0 ? -1 : 1;

  alttabend();

  at.mon = selmon;
  if (!alttabsnapshot(at.mon))
    return;
  at.active = 1;
  at.prev = selmon->sel;

  /* Forward starts at the previous MRU window, backward at the oldest one. */
  at.sel = dir > 0 ? (at.n > 1) : at.n - 1;

  alttabcreatewin();
  alttabscroll();
  alttabsync();
  alttabdrawall();

  if (alttabgrab())
  {
    alttabloop();
    XUngrabKeyboard(dpy, CurrentTime);
  }
  alttabend();
}
