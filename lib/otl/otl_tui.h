/*
 *   Author:    Maximilian Hoffmann
 *   Date:      10.12.2026
 *   Name:      otl_tui.h
 *   Version:   1.0.0
 *   Lizenz:    GPL v.2
 */


#ifndef _OTL_TUI_H_
#define _OTL_TUI_H_

#ifdef _OTL_DEF_STATIC
  #define OTL_DEF static
#else
  #define OTL_DEF extern
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---------------------------------------------------------------------------
 * Interface
 * ------------------------------------------------------------------------- */

typedef struct {
  void* (*otl_malloc)(size_t);
  void  (*otl_free)(void*);
  void  (*otl_tx)(const char*, uint32_t);
  void  (*otl_rx)(char*, uint32_t*, uint32_t);
} OTL_TUI_INTERFACE_HDL;

/* ---------------------------------------------------------------------------
 * Position
 * ------------------------------------------------------------------------- */

typedef struct {
  int x;
  int y;
} OTL_TUI_POS;

/* ---------------------------------------------------------------------------
 * Color
 * ------------------------------------------------------------------------- */

typedef enum {
  OTL_TUI_COLOR_DEFAULT,
  OTL_TUI_COLOR_BLACK,
  OTL_TUI_COLOR_RED,
  OTL_TUI_COLOR_GREEN,
  OTL_TUI_COLOR_YELLOW,
  OTL_TUI_COLOR_BLUE,
  OTL_TUI_COLOR_MAGENTA,
  OTL_TUI_COLOR_CYAN,
  OTL_TUI_COLOR_WHITE,
  OTL_TUI_COLOR_BRIGHT_BLACK,
  OTL_TUI_COLOR_BRIGHT_RED,
  OTL_TUI_COLOR_BRIGHT_GREEN,
  OTL_TUI_COLOR_BRIGHT_YELLOW,
  OTL_TUI_COLOR_BRIGHT_BLUE,
  OTL_TUI_COLOR_BRIGHT_MAGENTA,
  OTL_TUI_COLOR_BRIGHT_CYAN,
  OTL_TUI_COLOR_BRIGHT_WHITE
} OTL_TUI_COLOR;

/* ---------------------------------------------------------------------------
 * Options
 * ------------------------------------------------------------------------- */

typedef struct {
  bool visible;
  OTL_TUI_COLOR color_foreground;
  OTL_TUI_COLOR color_background;
  OTL_TUI_POS pos_start;
  OTL_TUI_POS pos_end;
} OTL_TUI_WIDGET_OPTIONS;

/* ---------------------------------------------------------------------------
 * Content
 * ------------------------------------------------------------------------- */

typedef union {
  int   i;
  float f;
  char  c;
  char* s;
  int   id;
} OTL_TUI_CONTENT;

/* ---------------------------------------------------------------------------
 * Widget
 * ------------------------------------------------------------------------- */

typedef enum {
  OTL_TUI_WIDGET_NONE,
  OTL_TUI_WIDGET_BACKGROUND,
  OTL_TUI_WIDGET_LINE,
  OTL_TUI_WIDGET_TEXT,
  OTL_TUI_WIDGET_INT,
  OTL_TUI_WIDGET_FLOAT,
  OTL_TUI_WIDGET_GROUP
} OTL_TUI_WIDGET_T;

typedef struct OTL_TUI_HDL OTL_TUI_HDL;
typedef struct OTL_TUI_WIDGET_HDL OTL_TUI_WIDGET_HDL;

typedef struct {
  OTL_TUI_WIDGET_HDL* next;
  OTL_TUI_WIDGET_HDL* prev;
} OTL_TUI_LINK;

struct OTL_TUI_WIDGET_HDL {
  OTL_TUI_HDL* hdl;
  OTL_TUI_WIDGET_T type;
  OTL_TUI_LINK link;
  OTL_TUI_WIDGET_OPTIONS options;
  OTL_TUI_CONTENT content;
  bool updated;
  uint32_t drawn_len;
  int group_id;
};

typedef OTL_TUI_WIDGET_HDL* OTL_TUI_WIDGET;

/* ---------------------------------------------------------------------------
 * Scene
 * ------------------------------------------------------------------------- */

typedef struct {
  OTL_TUI_WIDGET_HDL* head;
  OTL_TUI_WIDGET_HDL* tail;
} OTL_TUI_SCENE_HDL;

/* ---------------------------------------------------------------------------
 * Input
 * ------------------------------------------------------------------------- */

typedef void (*OTL_TUI_INPUT_CALLBACK)(OTL_TUI_HDL* hdl, void* args);

typedef struct OTL_TUI_INPUT_HDL OTL_TUI_INPUT_HDL;

struct OTL_TUI_INPUT_HDL {
  OTL_TUI_HDL* hdl;
  OTL_TUI_INPUT_HDL* next;
  OTL_TUI_INPUT_HDL* prev;
  char c;
  OTL_TUI_INPUT_CALLBACK callback;
  void* args;
};

typedef OTL_TUI_INPUT_HDL* OTL_TUI_INPUT;

typedef struct {
  OTL_TUI_INPUT_HDL* head;
  OTL_TUI_INPUT_HDL* tail;
} OTL_TUI_INPUT_LIST_HDL;

/* ---------------------------------------------------------------------------
 * TUI
 * ------------------------------------------------------------------------- */

typedef struct {
  uint32_t update_rate;
  uint32_t update_count;
  uint32_t current_group_id;
  bool redraw_all;
  int group_count;
} OTL_TUI_OPTIONS;

struct OTL_TUI_HDL {
  OTL_TUI_INTERFACE_HDL interface;
  OTL_TUI_SCENE_HDL* scene;
  OTL_TUI_OPTIONS* options;
  OTL_TUI_INPUT_LIST_HDL* inputs;
};

OTL_DEF bool otl_tui_create(OTL_TUI_HDL* hdl,
                            void* (*otl_interface_malloc)(size_t),
                            void  (*otl_interface_free)(void*),
                            void  (*otl_interface_tx)(const char*, uint32_t),
                            void  (*otl_interface_rx)(char*, uint32_t*, uint32_t));
OTL_DEF void otl_tui_free(OTL_TUI_HDL* hdl);

OTL_DEF void otl_update(OTL_TUI_HDL* hdl);
OTL_DEF void otl_update_rate(OTL_TUI_HDL* hdl, uint32_t rate);

OTL_DEF OTL_TUI_WIDGET otl_widget_create(OTL_TUI_HDL* hdl, OTL_TUI_WIDGET_T type);
OTL_DEF void otl_widget_destroy(OTL_TUI_WIDGET widget);

OTL_DEF void otl_widget_pos(OTL_TUI_WIDGET widget, OTL_TUI_POS pos_a, OTL_TUI_POS pos_b);
OTL_DEF void otl_widget_color_foreground(OTL_TUI_WIDGET widget, OTL_TUI_COLOR color);
OTL_DEF void otl_widget_color_background(OTL_TUI_WIDGET widget, OTL_TUI_COLOR color);
OTL_DEF void otl_widget_show(OTL_TUI_WIDGET widget, bool visible);
OTL_DEF bool otl_widget_ctl_list(OTL_TUI_WIDGET widget, ...);

#define otl_widget_ctl(...) otl_widget_ctl_list(__VA_ARGS__, NULL)

OTL_DEF OTL_TUI_INPUT otl_input_create(OTL_TUI_HDL* hdl, char c,
                                       OTL_TUI_INPUT_CALLBACK callback, void* args);
OTL_DEF void otl_input_destroy(OTL_TUI_INPUT input);



#ifdef OTL_TUI_IMPLEMENTATION
#ifndef OTL_TUI_IMPLEMENTATION_DONE
#define OTL_TUI_IMPLEMENTATION_DONE

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * Internal
 * ------------------------------------------------------------------------- */

static int otl_priv_min(int a, int b) { return a < b ? a : b; }
static int otl_priv_max(int a, int b) { return a > b ? a : b; }

static void otl_priv_tx(OTL_TUI_HDL* hdl, const char* buf, uint32_t len) {
  if (hdl->interface.otl_tx != NULL && len > 0) hdl->interface.otl_tx(buf, len);
}

static void otl_priv_tx_str(OTL_TUI_HDL* hdl, const char* str) {
  otl_priv_tx(hdl, str, (uint32_t)strlen(str));
}

static void otl_priv_tx_spaces(OTL_TUI_HDL* hdl, uint32_t n) {
  static const char spaces[] = "                ";
  const uint32_t max = (uint32_t)(sizeof(spaces) - 1);
  while (n > 0) {
    uint32_t chunk = n > max ? max : n;
    otl_priv_tx(hdl, spaces, chunk);
    n -= chunk;
  }
}

static void otl_priv_cursor(OTL_TUI_HDL* hdl, int x, int y) {
  char buf[24];
  int len = snprintf(buf, sizeof(buf), "\x1b[%d;%dH", y + 1, x + 1);
  if (len > 0) otl_priv_tx(hdl, buf, (uint32_t)len);
}

static int otl_priv_color_code(OTL_TUI_COLOR color, int base) {
  if (color == OTL_TUI_COLOR_DEFAULT) return base + 9;
  if (color <= OTL_TUI_COLOR_WHITE)   return base + (int)(color - OTL_TUI_COLOR_BLACK);
  return base + 60 + (int)(color - OTL_TUI_COLOR_BRIGHT_BLACK);
}

static void otl_priv_color(OTL_TUI_HDL* hdl, OTL_TUI_COLOR fg, OTL_TUI_COLOR bg) {
  char buf[16];
  int len = snprintf(buf, sizeof(buf), "\x1b[%d;%dm",
                     otl_priv_color_code(fg, 30), otl_priv_color_code(bg, 40));
  if (len > 0) otl_priv_tx(hdl, buf, (uint32_t)len);
}

static void otl_priv_color_reset(OTL_TUI_HDL* hdl) {
  otl_priv_tx_str(hdl, "\x1b[0m");
}

static OTL_TUI_COLOR otl_priv_bg_at(OTL_TUI_WIDGET w, int x, int y) {
  if (w->options.color_background != OTL_TUI_COLOR_DEFAULT) return w->options.color_background;

  for (OTL_TUI_WIDGET bg = w->hdl->scene->tail; bg != NULL; bg = bg->link.prev) {
    if (bg->type != OTL_TUI_WIDGET_BACKGROUND || !bg->options.visible) continue;
    OTL_TUI_POS a = bg->options.pos_start, b = bg->options.pos_end;
    if (x < otl_priv_min(a.x, b.x) || x > otl_priv_max(a.x, b.x)) continue;
    if (y < otl_priv_min(a.y, b.y) || y > otl_priv_max(a.y, b.y)) continue;
    return bg->options.color_background;
  }
  return OTL_TUI_COLOR_DEFAULT;
}

static void otl_priv_draw_background(OTL_TUI_WIDGET w) {
  OTL_TUI_POS a = w->options.pos_start, b = w->options.pos_end;
  int x0 = otl_priv_min(a.x, b.x), x1 = otl_priv_max(a.x, b.x);
  int y0 = otl_priv_min(a.y, b.y), y1 = otl_priv_max(a.y, b.y);

  otl_priv_color(w->hdl, w->options.color_foreground, w->options.color_background);
  for (int y = y0; y <= y1; y++) {
    otl_priv_cursor(w->hdl, x0, y);
    otl_priv_tx_spaces(w->hdl, (uint32_t)(x1 - x0 + 1));
  }
}

static void otl_priv_draw_line(OTL_TUI_WIDGET w) {
  int x0 = w->options.pos_start.x, y0 = w->options.pos_start.y;
  int x1 = w->options.pos_end.x,   y1 = w->options.pos_end.y;
  int dx =  abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  int last_bg = -1;

  for (;;) {
    OTL_TUI_COLOR bg = otl_priv_bg_at(w, x0, y0);
    if ((int)bg != last_bg) {
      otl_priv_color(w->hdl, w->options.color_foreground, bg);
      last_bg = (int)bg;
    }
    otl_priv_cursor(w->hdl, x0, y0);
    otl_priv_tx(w->hdl, &w->content.c, 1);

    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static uint32_t otl_priv_width(OTL_TUI_WIDGET w) {
  OTL_TUI_WIDGET_OPTIONS* o = &w->options;
  if (o->pos_end.x < o->pos_start.x) return 0;
  return (uint32_t)(o->pos_end.x - o->pos_start.x + 1);
}

static void otl_priv_draw_value(OTL_TUI_WIDGET w) {
  OTL_TUI_WIDGET_OPTIONS* o = &w->options;
  char buf[32];
  const char* str = buf;

  switch (w->type) {
    case OTL_TUI_WIDGET_INT:
      snprintf(buf, sizeof(buf), "%d", w->content.i);
      break;
    case OTL_TUI_WIDGET_FLOAT:
      snprintf(buf, sizeof(buf), "%.2f", (double)w->content.f);
      break;
    case OTL_TUI_WIDGET_TEXT:
      str = w->content.s != NULL ? w->content.s : "";
      break;
    default:
      return;
  }

  uint32_t len = (uint32_t)strlen(str);
  uint32_t width = otl_priv_width(w);
  if (width > 0 && len > width) len = width;

  otl_priv_color(w->hdl, o->color_foreground, otl_priv_bg_at(w, o->pos_start.x, o->pos_start.y));
  otl_priv_cursor(w->hdl, o->pos_start.x, o->pos_start.y);
  otl_priv_tx(w->hdl, str, len);

  uint32_t pad_to = width > w->drawn_len ? width : w->drawn_len;
  if (pad_to > len) otl_priv_tx_spaces(w->hdl, pad_to - len);

  w->drawn_len = width > 0 ? width : len;
}

static void otl_priv_draw(OTL_TUI_WIDGET w) {
  if (!w->options.visible) return;

  switch (w->type) {
    case OTL_TUI_WIDGET_NONE:       return;
    case OTL_TUI_WIDGET_GROUP:      return;
    case OTL_TUI_WIDGET_BACKGROUND: otl_priv_draw_background(w); break;
    case OTL_TUI_WIDGET_LINE:       otl_priv_draw_line(w);       break;
    default:                        otl_priv_draw_value(w);      break;
  }
  otl_priv_color_reset(w->hdl);
}

static void otl_priv_draw_all(OTL_TUI_HDL* hdl) {
  OTL_TUI_WIDGET w;

  otl_priv_color_reset(hdl);
  otl_priv_tx_str(hdl, "\x1b[2J");

  for (w = hdl->scene->head; w != NULL; w = w->link.next) {
    w->updated = false;
    w->drawn_len = 0;
    if (w->type == OTL_TUI_WIDGET_BACKGROUND) otl_priv_draw(w);
  }
  for (w = hdl->scene->head; w != NULL; w = w->link.next) {
    if (w->type != OTL_TUI_WIDGET_BACKGROUND) otl_priv_draw(w);
  }
}

static void otl_priv_changed(OTL_TUI_WIDGET w, bool layout) {
  if (layout || w->type == OTL_TUI_WIDGET_BACKGROUND) w->hdl->options->redraw_all = true;
  else                                                w->updated = true;
}

static void otl_priv_content_clear(OTL_TUI_WIDGET w) {
  if (w->type == OTL_TUI_WIDGET_TEXT && w->content.s != NULL) {
    w->hdl->interface.otl_free(w->content.s);
    w->content.s = NULL;
  }
}

/* Reads everything pending on rx, keeps only the last character and runs the
 * callback of the first input registered for it. */
static void otl_priv_input_process(OTL_TUI_HDL* hdl) {
  if (hdl->interface.otl_rx == NULL) return;

  char buf[32];
  uint32_t len;
  bool received = false;
  char last = '\0';

  do {
    len = 0;
    hdl->interface.otl_rx(buf, &len, (uint32_t)sizeof(buf));
    if (len == 0 || len > sizeof(buf)) break;
    last = buf[len - 1];
    received = true;
  } while (len == sizeof(buf));

  if (!received) return;

  for (OTL_TUI_INPUT in = hdl->inputs->head; in != NULL; in = in->next) {
    if (in->c != last) continue;
    if (in->callback != NULL) in->callback(hdl, in->args);
    return;
  }
}

/* ---------------------------------------------------------------------------
 * TUI
 * ------------------------------------------------------------------------- */

OTL_DEF bool otl_tui_create(OTL_TUI_HDL* hdl,
                            void* (*otl_interface_malloc)(size_t),
                            void  (*otl_interface_free)(void*),
                            void  (*otl_interface_tx)(const char*, uint32_t),
                            void  (*otl_interface_rx)(char*, uint32_t*, uint32_t)) {
  if (hdl == NULL) goto err_1;
  if (otl_interface_malloc == NULL || otl_interface_free == NULL) goto err_1;

  memset(hdl, 0, sizeof(OTL_TUI_HDL));
  hdl->interface.otl_malloc = otl_interface_malloc;
  hdl->interface.otl_free   = otl_interface_free;
  hdl->interface.otl_tx     = otl_interface_tx;
  hdl->interface.otl_rx     = otl_interface_rx;

  hdl->scene = hdl->interface.otl_malloc(sizeof(OTL_TUI_SCENE_HDL));
  if (hdl->scene == NULL) goto err_1;
  memset(hdl->scene, 0, sizeof(OTL_TUI_SCENE_HDL));

  hdl->options = hdl->interface.otl_malloc(sizeof(OTL_TUI_OPTIONS));
  if (hdl->options == NULL) goto err_2;
  memset(hdl->options, 0, sizeof(OTL_TUI_OPTIONS));
  hdl->options->update_rate      = 10;
  hdl->options->redraw_all       = true;
  hdl->options->current_group_id = 0;

  hdl->inputs = hdl->interface.otl_malloc(sizeof(OTL_TUI_INPUT_LIST_HDL));
  if (hdl->inputs == NULL) goto err_3;
  memset(hdl->inputs, 0, sizeof(OTL_TUI_INPUT_LIST_HDL));

  return true;

err_3:
  hdl->interface.otl_free(hdl->options);
  hdl->options = NULL;
err_2:
  hdl->interface.otl_free(hdl->scene);
  hdl->scene = NULL;
err_1:
  return false;
}

OTL_DEF void otl_tui_free(OTL_TUI_HDL* hdl) {
  if (hdl == NULL || hdl->scene == NULL || hdl->options == NULL || hdl->inputs == NULL) return;

  int bottom = -1;
  for (OTL_TUI_WIDGET w = hdl->scene->head; w != NULL; w = w->link.next) {
    if (!w->options.visible) continue;
    if (w->type == OTL_TUI_WIDGET_NONE || w->type == OTL_TUI_WIDGET_GROUP) continue;
    bottom = otl_priv_max(bottom, w->options.pos_start.y);
    if (w->type == OTL_TUI_WIDGET_BACKGROUND || w->type == OTL_TUI_WIDGET_LINE) {
      bottom = otl_priv_max(bottom, w->options.pos_end.y);
    }
  }
  if (bottom >= 0) {
    otl_priv_color_reset(hdl);
    otl_priv_cursor(hdl, 0, bottom + 1);
  }

  while (hdl->scene->head != NULL) otl_widget_destroy(hdl->scene->head);

  hdl->interface.otl_free(hdl->scene);
  hdl->scene = NULL;
  hdl->interface.otl_free(hdl->options);
  hdl->options = NULL;

  while (hdl->inputs->head != NULL) otl_input_destroy(hdl->inputs->head);
  hdl->interface.otl_free(hdl->inputs);
  hdl->inputs = NULL;
}

OTL_DEF void otl_update(OTL_TUI_HDL* hdl) {
  if (hdl == NULL || hdl->scene == NULL || hdl->options == NULL || hdl->inputs == NULL) return;

  otl_priv_input_process(hdl);

  if (hdl->options->update_rate > 0 && ++hdl->options->update_count >= hdl->options->update_rate) {
    hdl->options->redraw_all = true;
  }

  if (hdl->options->redraw_all) {
    hdl->options->redraw_all = false;
    hdl->options->update_count = 0;
    otl_priv_draw_all(hdl);
    return;
  }

  for (OTL_TUI_WIDGET w = hdl->scene->head; w != NULL; w = w->link.next) {
    if (!w->updated) continue;
    w->updated = false;
    otl_priv_draw(w);
  }
}

OTL_DEF void otl_update_rate(OTL_TUI_HDL* hdl, uint32_t rate) {
  if (hdl == NULL || hdl->options == NULL) return;
  hdl->options->update_rate  = rate;
  hdl->options->update_count = 0;
}

/* ---------------------------------------------------------------------------
 * Widget
 * ------------------------------------------------------------------------- */

OTL_DEF OTL_TUI_WIDGET otl_widget_create(OTL_TUI_HDL* hdl, OTL_TUI_WIDGET_T type) {
  if (hdl == NULL || hdl->scene == NULL || hdl->options == NULL) return NULL;

  OTL_TUI_WIDGET w = hdl->interface.otl_malloc(sizeof(OTL_TUI_WIDGET_HDL));
  if (w == NULL) return NULL;
  memset(w, 0, sizeof(OTL_TUI_WIDGET_HDL));

  w->hdl  = hdl;
  w->type = type;
  w->options.visible   = true;
  w->options.pos_end.x = -1;
  w->options.pos_end.y = -1;
  w->group_id = 0;

  if (type == OTL_TUI_WIDGET_LINE)  w->content.c = '-';
  if (type == OTL_TUI_WIDGET_GROUP) w->content.id = ++hdl->options->group_count;

  if (type == OTL_TUI_WIDGET_GROUP) w->group_id = hdl->options->current_group_id++;

  w->link.prev = hdl->scene->tail;
  if (hdl->scene->tail != NULL) hdl->scene->tail->link.next = w;
  else                          hdl->scene->head = w;
  hdl->scene->tail = w;

  otl_priv_changed(w, false);
  return w;
}

OTL_DEF void otl_widget_destroy(OTL_TUI_WIDGET widget) {
  if (widget == NULL) return;
  OTL_TUI_SCENE_HDL* scene = widget->hdl->scene;

  if (widget->link.prev != NULL) widget->link.prev->link.next = widget->link.next;
  else                           scene->head = widget->link.next;
  if (widget->link.next != NULL) widget->link.next->link.prev = widget->link.prev;
  else                           scene->tail = widget->link.prev;

  if (widget->type == OTL_TUI_WIDGET_GROUP) {
    for (OTL_TUI_WIDGET w = scene->head; w != NULL; w = w->link.next) {
      if (w->group_id == widget->content.id) w->group_id = 0;
    }
  }

  widget->hdl->options->redraw_all = true;
  otl_priv_content_clear(widget);
  widget->hdl->interface.otl_free(widget);
}

OTL_DEF void otl_widget_pos(OTL_TUI_WIDGET widget, OTL_TUI_POS pos_a, OTL_TUI_POS pos_b) {
  if (widget == NULL) return;
  uint32_t old_width = otl_priv_width(widget);
  widget->options.pos_start = pos_a;
  widget->options.pos_end   = pos_b;
  uint32_t width = otl_priv_width(widget);

  if (widget->type == OTL_TUI_WIDGET_TEXT && width != old_width) {
    char* old = widget->content.s;
    char* buf = NULL;
    if (width > 0) buf = widget->hdl->interface.otl_malloc(width + 1);
    if (buf != NULL) {
      buf[0] = '\0';
      if (old != NULL) {
        strncpy(buf, old, width);
        buf[width] = '\0';
      }
    }
    otl_priv_content_clear(widget);
    widget->content.s = buf;
  }

  otl_priv_changed(widget, true);
}

OTL_DEF void otl_widget_color_foreground(OTL_TUI_WIDGET widget, OTL_TUI_COLOR color) {
  if (widget == NULL) return;
  widget->options.color_foreground = color;
  otl_priv_changed(widget, false);
}

OTL_DEF void otl_widget_color_background(OTL_TUI_WIDGET widget, OTL_TUI_COLOR color) {
  if (widget == NULL) return;
  widget->options.color_background = color;
  otl_priv_changed(widget, false);
}

OTL_DEF void otl_widget_show(OTL_TUI_WIDGET widget, bool visible) {
  if (widget == NULL || widget->options.visible == visible) return;
  widget->options.visible = visible;
  otl_priv_changed(widget, true);

  if (widget->type != OTL_TUI_WIDGET_GROUP) return;
  for (OTL_TUI_WIDGET w = widget->hdl->scene->head; w != NULL; w = w->link.next) {
    if (w->group_id == widget->content.id) otl_widget_show(w, visible);
  }
}

OTL_DEF bool otl_widget_ctl_list(OTL_TUI_WIDGET widget, ...) {
  if (widget == NULL) return false;

  OTL_TUI_CONTENT* c = &widget->content;
  bool ok = true;
  bool changed = false;
  va_list args;
  va_start(args, widget);

  switch (widget->type) {
    case OTL_TUI_WIDGET_INT: {
      int v = va_arg(args, int);
      changed = v != c->i;
      c->i = v;
      break;
    }
    
    case OTL_TUI_WIDGET_FLOAT: {
      float v = (float)va_arg(args, double);
      changed = v != c->f;
      c->f = v;
      break;
    }
    
    case OTL_TUI_WIDGET_LINE: {
      char v = (char)va_arg(args, int);
      changed = v != c->c;
      c->c = v;
      break;
    }
    
    case OTL_TUI_WIDGET_TEXT: {
      const char* v = va_arg(args, const char*);
      char* s = c->s;
      if (s == NULL) { ok = false; break; }
      if (v == NULL) v = "";
      uint32_t width = otl_priv_width(widget);
      uint32_t n = 0;
      for (; n < width && v[n] != '\0'; n++) {
        if (s[n] != v[n]) changed = true;
        s[n] = v[n];
      }
      if (s[n] != '\0') changed = true;
      s[n] = '\0';
      break;
    }

    case OTL_TUI_WIDGET_GROUP: {
      OTL_TUI_WIDGET w;
      while ((w = va_arg(args, OTL_TUI_WIDGET)) != NULL) {
        if (w == widget || w->hdl != widget->hdl) { ok = false; continue; }
        w->group_id = widget->content.id;
        otl_widget_show(w, widget->options.visible);
      }
      break;
    }
    default:
      ok = false;
      break;
  }

  va_end(args);
  if (changed) otl_priv_changed(widget, false);
  return ok;
}

/* ---------------------------------------------------------------------------
 * Input
 * ------------------------------------------------------------------------- */

OTL_DEF OTL_TUI_INPUT otl_input_create(OTL_TUI_HDL* hdl, char c,
                                       OTL_TUI_INPUT_CALLBACK callback, void* args) {
  if (hdl == NULL || hdl->inputs == NULL || callback == NULL) return NULL;

  OTL_TUI_INPUT in = hdl->interface.otl_malloc(sizeof(OTL_TUI_INPUT_HDL));
  if (in == NULL) return NULL;
  memset(in, 0, sizeof(OTL_TUI_INPUT_HDL));

  in->hdl      = hdl;
  in->c        = c;
  in->callback = callback;
  in->args     = args;

  in->prev = hdl->inputs->tail;
  if (hdl->inputs->tail != NULL) hdl->inputs->tail->next = in;
  else                           hdl->inputs->head = in;
  hdl->inputs->tail = in;

  return in;
}

OTL_DEF void otl_input_destroy(OTL_TUI_INPUT input) {
  if (input == NULL) return;
  OTL_TUI_INPUT_LIST_HDL* list = input->hdl->inputs;

  if (input->prev != NULL) input->prev->next = input->next;
  else                     list->head = input->next;
  if (input->next != NULL) input->next->prev = input->prev;
  else                     list->tail = input->prev;

  input->hdl->interface.otl_free(input);
}

#endif // OTL_TUI_IMPLEMENTATION_DONE
#endif // OTL_TUI_IMPLEMENTATION
#endif // _OTL_TUI_H_
