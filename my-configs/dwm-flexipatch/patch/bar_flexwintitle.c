/* Flexwintitle properties, you can override these in your config.h if you want. */
#ifndef FLEXWINTITLE_BORDERS
#define FLEXWINTITLE_BORDERS 0 // 0 = off, 1 = on
#endif
#ifndef FLEXWINTITLE_SHOWFLOATING
#define FLEXWINTITLE_SHOWFLOATING 0 // whether to show titles for floating windows, hidden clients are always shown
#endif
#ifndef FLEXWINTITLE_MASTERWEIGHT
#define FLEXWINTITLE_MASTERWEIGHT 9 // master weight compared to stack, hidden and floating window titles
#endif
#ifndef FLEXWINTITLE_STACKWEIGHT
#define FLEXWINTITLE_STACKWEIGHT 3 // stack weight compared to master, hidden and floating window titles
#endif
#ifndef FLEXWINTITLE_HIDDENWEIGHT
#define FLEXWINTITLE_HIDDENWEIGHT 1 // hidden window title weight
#endif
#ifndef FLEXWINTITLE_FLOATWEIGHT
#define FLEXWINTITLE_FLOATWEIGHT 1 // floating window title weight, set to 0 to not show floating windows
#endif

#define SCHEMEFOR(c) getschemefor(m, c, groupactive == c)

enum
{
  GRP_NOSELECTION,
  GRP_MASTER,
  GRP_STACK1,
  GRP_STACK2,
  GRP_FLOAT,
  GRP_HIDDEN
};

int width_flexwintitle(Bar* bar, BarArg* a)
{
  return a->w;
}

int draw_flexwintitle(Bar* bar, BarArg* a)
{
  drw_rect(drw, a->x, a->y, a->w, a->h, 1, 1);
  return flextitlecalculate(bar->mon, a->x, a->w, -1, flextitledraw, NULL, a);
}

int click_flexwintitle(Bar* bar, Arg* arg, BarArg* a)
{
  flextitlecalculate(bar->mon, 0, a->w, a->x, flextitleclick, arg, a);
  return ClkWinTitle;
}

Client* flextitledrawarea(Monitor* m, Client* c, int x, int r, int w, int max_clients, int scheme, int draw_tiled, int draw_hidden, int draw_floating, int passx, void (*tabfn)(Monitor*, Client*, int, int, int, int, Arg* arg, BarArg* barg), Arg* arg, BarArg* barg)
{
  int i;
  for (i = 0; c && i < max_clients; c = c->snext)
  {
    if (ISVISIBLE(c) && ((draw_tiled && !c->isfloating && !HIDDEN(c)) || (draw_floating && c->isfloating && !HIDDEN(c)) || (draw_hidden && HIDDEN(c))))
    {
      tabfn(m, c, passx, x, w + (i < r ? 1 : 0), scheme, arg, barg);
      x += w + (i < r ? 1 : 0);
      i++;
    }
  }
  return c;
}

int getschemefor(Monitor* m, int group, int activegroup)
{
  switch (group)
  {
  case GRP_NOSELECTION:
  case GRP_MASTER:
  case GRP_STACK1:
  case GRP_STACK2:
    if (m->lt[m->sellt]->arrange == &tile)
      return (activegroup ? SchemeFlexActTTB : SchemeFlexInaTTB);
    if (m->lt[m->sellt]->arrange == &monocle)
      return (activegroup ? SchemeFlexActMONO : SchemeFlexInaMONO);
    return SchemeTitleNorm;
  case GRP_HIDDEN:
    return SchemeHidNorm;
  case GRP_FLOAT:
    return (activegroup ? SchemeFlexActFloat : SchemeFlexInaFloat);
  }
  return SchemeTitleNorm;
}

int getselschemefor(int scheme)
{
  if (scheme == SchemeFlexActFloat || scheme == SchemeFlexInaFloat)
    return SchemeFlexSelFloat;
  if (scheme >= SchemeFlexInaTTB)
    return scheme + SchemeFlexInaTTB - SchemeFlexActTTB;
  if (scheme >= SchemeFlexActTTB)
    return scheme + SchemeFlexSelTTB - SchemeFlexActTTB;
  return SchemeTitleSel;
}

void flextitledraw(Monitor* m, Client* c, int unused, int x, int w, int tabscheme, Arg* arg, BarArg* a)
{
  if (!c)
    return;
  int i, nclienttags = 0, nviewtags = 0;
  int tpad = lrpad / 2;
  int tx = x;
  int tw = w;

  int clientscheme = (c == selmon->sel && HIDDEN(c) ? SchemeHidSel : HIDDEN(c) ? SchemeHidNorm : c == selmon->sel ? getselschemefor(tabscheme) : c->isurgent ? SchemeUrg : tabscheme);

  drw_setscheme(drw, scheme[clientscheme]);
  XSetWindowBorder(dpy, c->win, scheme[clientscheme][ColBorder].pixel);

  if (w <= TEXTW("A") - lrpad + tpad) // reduce text padding if wintitle is too small
    tpad = (w - TEXTW("A") + lrpad < 0 ? 0 : (w - TEXTW("A") + lrpad) / 2);

  XSetForeground(drw->dpy, drw->gc, drw->scheme[ColBg].pixel);
  XFillRectangle(drw->dpy, drw->drawable, drw->gc, x, a->y, w, a->h);

  tx += tpad;
  tw -= lrpad;

  drw_text(drw, tx, a->y, tw, a->h, 0, c->name, 0, False);
  drawstateindicator(m, c, 1, x + 2, a->y, w, a->h, 0, 0, 0);

  if (FLEXWINTITLE_BORDERS)
  {
    XSetForeground(drw->dpy, drw->gc, scheme[SchemeSel][ColBorder].pixel);
    XFillRectangle(drw->dpy, drw->drawable, drw->gc, x, a->y, 1, a->h);
    XFillRectangle(drw->dpy, drw->drawable, drw->gc, x + w - (x + w >= a->w ? 1 : 0), a->y, 1, a->h);
  }

  /* Optional tags icons */
  for (i = 0; i < NUMTAGS; i++)
  {
    if ((m->tagset[m->seltags] >> i) & 1)
      nviewtags++;
    if ((c->tags >> i) & 1)
      nclienttags++;
  }

  if (TAGSINDICATOR == 2 || nclienttags > 1 || nviewtags > 1)
    drawindicator(m, c, 1, x, a->y, w, a->h, 0, 0, 0, INDICATOR_RIGHT_TAGS);
}

#ifndef HIDDEN
#define HIDDEN(C) 0
#endif

void flextitleclick(Monitor* m, Client* c, int passx, int x, int w, int unused, Arg* arg, BarArg* barg)
{
  if (passx >= x && passx <= x + w)
    arg->v = c;
}

/* Tiling role of a visible client, independent of the order the title boxes are drawn in. */
static int flextitlegroup(Monitor* m, Client* c)
{
  Client* t;
  int i = 0;

  if (HIDDEN(c))
    return GRP_HIDDEN;
  if (c->isfloating)
    return GRP_FLOAT;
  for (t = m->clients; t && t != c; t = t->next)
    if (ISVISIBLE(t) && !HIDDEN(t) && !t->isfloating)
      i++;
  return i < m->nmaster ? GRP_MASTER : GRP_STACK1;
}

int flextitlecalculate(Monitor* m, int offx, int tabw, int passx, void (*tabfn)(Monitor*, Client*, int, int, int, int, Arg* arg, BarArg* barg), Arg* arg, BarArg* barg)
{
  Client* c;
  int n, fixed = 0; // layout configuration
  int clientsnmaster = 0, clientsnstack = 0, clientsnfloating = 0, clientsnhidden = 0;
  int i, w, r, num = 0, den, fulllayout = 0;
  int groupactive = 0;
  int group, weight, x, cw;
  int rw, rr;

  for (c = m->clients; c; c = c->next)
  {
    if (!ISVISIBLE(c))
      continue;
    switch (flextitlegroup(m, c))
    {
    case GRP_HIDDEN:
      if (FLEXWINTITLE_HIDDENWEIGHT)
        clientsnhidden++;
      break;
    case GRP_FLOAT:
      if (FLEXWINTITLE_FLOATWEIGHT)
        clientsnfloating++;
      break;
    case GRP_MASTER:
      clientsnmaster++;
      break;
    default:
      clientsnstack++;
      break;
    }
  }

  groupactive = m->sel ? flextitlegroup(m, m->sel) : GRP_NOSELECTION;

  n = clientsnmaster + clientsnstack + clientsnfloating + clientsnhidden;
  if (n == 0)
    return 0;

  /* Certain layouts have no master / stack areas */
  if (!m->lt[m->sellt]->arrange                            // floating layout
      || (!n || (!fixed && m->nmaster && n <= m->nmaster)) // no master
      || m->lt[m->sellt]->arrange == &monocle)
    fulllayout = 1;

  num = tabw;

  /* Title boxes follow the focus stack (m->stack), i.e. the same MRU order as the alt-tab switcher. */

  /* floating mode */
  if ((fulllayout && FLEXWINTITLE_FLOATWEIGHT > 0) || clientsnmaster + clientsnstack == 0 || !m->lt[m->sellt]->arrange)
  {
    den = n;
    w = num / den;
    r = num % den;                                                                                                                                                                                            // rest
    flextitledrawarea(m, m->stack, offx, r, w, den, !m->lt[m->sellt]->arrange ? SchemeFlexActFloat : SCHEMEFOR(GRP_MASTER), 1, FLEXWINTITLE_HIDDENWEIGHT, FLEXWINTITLE_FLOATWEIGHT, passx, tabfn, arg, barg); // floating
    /* no master and stack mode, e.g. monocole, grid layouts, fibonacci */
  }
  else if (fulllayout)
  {
    den = clientsnmaster + clientsnstack + clientsnhidden;
    w = num / den;
    r = num % den;                                                                                                                    // rest
    flextitledrawarea(m, m->stack, offx, r, w, den, SCHEMEFOR(GRP_MASTER), 1, FLEXWINTITLE_HIDDENWEIGHT, 0, passx, tabfn, arg, barg); // full
    /* tiled mode */
  }
  else
  {
    den = clientsnmaster * FLEXWINTITLE_MASTERWEIGHT + clientsnstack * FLEXWINTITLE_STACKWEIGHT + clientsnfloating * FLEXWINTITLE_FLOATWEIGHT + clientsnhidden * FLEXWINTITLE_HIDDENWEIGHT;
    w = num / den; // weight width per client
    r = num % den; // weight rest width
    rw = r / n;    // rest incr per client
    rr = r % n;    // rest rest

    /* Each box keeps the width and scheme of its tiling role, but boxes are placed in MRU order. */
    for (i = 0, x = offx, c = m->stack; c; c = c->snext)
    {
      if (!ISVISIBLE(c))
        continue;
      group = flextitlegroup(m, c);
      switch (group)
      {
      case GRP_HIDDEN:
        weight = FLEXWINTITLE_HIDDENWEIGHT;
        break;
      case GRP_FLOAT:
        weight = FLEXWINTITLE_FLOATWEIGHT;
        break;
      case GRP_MASTER:
        weight = FLEXWINTITLE_MASTERWEIGHT;
        break;
      default:
        weight = FLEXWINTITLE_STACKWEIGHT;
        break;
      }
      if (!weight)
        continue;
      cw = w * weight + rw + (i < rr ? 1 : 0);
      tabfn(m, c, passx, x, cw, SCHEMEFOR(group), arg, barg);
      x += cw;
      i++;
    }
  }
  return 1;
}
