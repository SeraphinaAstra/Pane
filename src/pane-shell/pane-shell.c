/* Pane shell: taskbar, Start menu and the activation watermark. */
#define _GNU_SOURCE
#include <linux/input-event-codes.h>
#include <pango/pangocairo.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include "foreign.h"
#include "layer.h"

#define BAR_H 40
#define START_W 96
#define CLOCK_W 80
#define TASK_W 180
#define ITEM_H 36
#define MENU_W 240
#define MAX_WIN 32

struct panel {
	struct wl_surface *surface;
	struct zwlr_layer_surface_v1 *layer;
	int w, h;
	void (*draw)(cairo_t *, int, int);
};
struct win {
	struct zwlr_foreign_toplevel_handle_v1 *handle;
	char title[128];
	int active, minimized;
};
struct item { const char *label, *cmd; };

static const struct item items[] = {
	{"Notepad", "pane-run notepad"},
	{"File Explorer", "pane-run explorer"},
	{"Command Prompt", "pane-run wineconsole"},
	{"Control Panel", "pane-run control"},
	{"Restart", "sudo /sbin/openrc-shutdown -r now"},
	{"Shut down", "sudo /sbin/openrc-shutdown -p now"},
};
#define N_ITEMS ((int)(sizeof items / sizeof *items))

static struct wl_display *display;
static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct wl_seat *seat;
static struct zwlr_layer_shell_v1 *shell;
static struct zwlr_foreign_toplevel_manager_v1 *manager;
static struct panel bar, menu, mark;
static struct win wins[MAX_WIN];
static int nwins, hover = -1, dirty;
static struct wl_surface *focus;
static double px, py;

static void text(cairo_t *cr, const char *s, double x, double y, double w,
		 const char *font, double alpha)
{
	PangoLayout *l = pango_cairo_create_layout(cr);
	PangoFontDescription *f = pango_font_description_from_string(font);
	pango_layout_set_font_description(l, f);
	pango_layout_set_text(l, s, -1);
	pango_layout_set_width(l, w * PANGO_SCALE);
	pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
	cairo_set_source_rgba(cr, 1, 1, 1, alpha);
	cairo_move_to(cr, x, y);
	pango_cairo_show_layout(cr, l);
	pango_font_description_free(f);
	g_object_unref(l);
}

/* Glossy green, Frutiger Aero style */
static void gloss(cairo_t *cr, double x, double y, double w, double h, double light)
{
	cairo_pattern_t *p = cairo_pattern_create_linear(0, y, 0, y + h);
	cairo_pattern_add_color_stop_rgb(p, 0, .50 + light, .82 + light, .45 + light);
	cairo_pattern_add_color_stop_rgb(p, .5, .20 + light, .62 + light, .25 + light);
	cairo_pattern_add_color_stop_rgb(p, .51, .11 + light, .50 + light, .18 + light);
	cairo_pattern_add_color_stop_rgb(p, 1, .18 + light, .66 + light, .27 + light);
	cairo_set_source(cr, p);
	cairo_rectangle(cr, x, y, w, h);
	cairo_fill(cr);
	cairo_pattern_destroy(p);
}

static int task_width(int w)
{
	int room = w - START_W - CLOCK_W;
	return nwins && room / nwins < TASK_W ? room / nwins : TASK_W;
}

static void draw_bar(cairo_t *cr, int w, int h)
{
	char clock[16];
	time_t now = time(NULL);
	int tw = task_width(w);

	gloss(cr, 0, 0, w, h, 0);
	gloss(cr, 0, 0, START_W, h, menu.surface ? .18 : .08);
	text(cr, "Start", 24, 10, START_W - 24, "DejaVu Sans Bold 12", 1);
	for (int i = 0; i < nwins; i++) {
		int x = START_W + i * tw;
		gloss(cr, x + 2, 4, tw - 4, h - 8, wins[i].active ? .16 : .04);
		text(cr, wins[i].title, x + 10, 12, tw - 18, "DejaVu Sans 10", 1);
	}
	strftime(clock, sizeof clock, "%H:%M", localtime(&now));
	text(cr, clock, w - CLOCK_W + 18, 11, CLOCK_W - 18, "DejaVu Sans 11", 1);
}

static void draw_menu(cairo_t *cr, int w, int h)
{
	gloss(cr, 0, 0, w, h, 0);
	cairo_set_source_rgba(cr, 0, .2, .05, .55);
	cairo_paint(cr);
	for (int i = 0; i < N_ITEMS; i++) {
		if (i == hover)
			gloss(cr, 4, i * ITEM_H + 4, w - 8, ITEM_H, .1);
		text(cr, items[i].label, 18, i * ITEM_H + 13, w - 24, "DejaVu Sans 11", 1);
	}
}

static void draw_mark(cairo_t *cr, int w, int h)
{
	(void)h;
	text(cr, "Activate Pane", 0, 0, w, "DejaVu Sans 16", .65);
	text(cr, "Go to Settings to activate Pane.", 0, 28, w, "DejaVu Sans 11", .65);
}

static void release(void *data, struct wl_buffer *buffer) { (void)data; wl_buffer_destroy(buffer); }
static const struct wl_buffer_listener buffer_listener = { release };

static void paint(struct panel *p)
{
	if (!p->surface || !p->w)
		return;
	int stride = p->w * 4, size = stride * p->h;
	int fd = memfd_create("pane-shell", MFD_CLOEXEC);
	if (fd < 0 || ftruncate(fd, size) < 0)
		exit(1);
	void *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (data == MAP_FAILED)
		exit(1);
	cairo_surface_t *s = cairo_image_surface_create_for_data(data,
		CAIRO_FORMAT_ARGB32, p->w, p->h, stride);
	cairo_t *cr = cairo_create(s);
	p->draw(cr, p->w, p->h);
	cairo_destroy(cr);
	cairo_surface_destroy(s);
	munmap(data, size);
	struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, size);
	struct wl_buffer *b = wl_shm_pool_create_buffer(pool, 0, p->w, p->h,
		stride, WL_SHM_FORMAT_ARGB8888);
	wl_shm_pool_destroy(pool);
	close(fd);
	wl_buffer_add_listener(b, &buffer_listener, NULL);
	wl_surface_attach(p->surface, b, 0, 0);
	wl_surface_damage_buffer(p->surface, 0, 0, p->w, p->h);
	wl_surface_commit(p->surface);
}

static void configure(void *data, struct zwlr_layer_surface_v1 *l,
		      uint32_t serial, uint32_t w, uint32_t h)
{
	struct panel *p = data;
	zwlr_layer_surface_v1_ack_configure(l, serial);
	p->w = w;
	p->h = h;
	paint(p);
}
static void destroy_panel(struct panel *p)
{
	if (!p->surface)
		return;
	zwlr_layer_surface_v1_destroy(p->layer);
	wl_surface_destroy(p->surface);
	p->surface = NULL;
	p->w = 0;
}
static void closed(void *data, struct zwlr_layer_surface_v1 *l) { (void)l; destroy_panel(data); }
static const struct zwlr_layer_surface_v1_listener layer_listener = { configure, closed };

static void create_panel(struct panel *p, uint32_t layer, uint32_t anchor,
			 int w, int h, int exclusive)
{
	p->surface = wl_compositor_create_surface(compositor);
	p->layer = zwlr_layer_shell_v1_get_layer_surface(shell, p->surface, NULL,
		layer, "pane-shell");
	zwlr_layer_surface_v1_set_anchor(p->layer, anchor);
	zwlr_layer_surface_v1_set_size(p->layer, w, h);
	zwlr_layer_surface_v1_set_exclusive_zone(p->layer, exclusive);
	zwlr_layer_surface_v1_add_listener(p->layer, &layer_listener, p);
}

static void toggle_menu(void)
{
	hover = -1;
	if (menu.surface) {
		destroy_panel(&menu);
	} else {
		create_panel(&menu, ZWLR_LAYER_SHELL_V1_LAYER_TOP,
			ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT,
			MENU_W, N_ITEMS * ITEM_H + 8, 0);
		wl_surface_commit(menu.surface);
	}
	dirty = 1;
}

static void launch(const char *cmd)
{
	if (fork() == 0) {
		signal(SIGCHLD, SIG_DFL);
		setsid();
		execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
		_exit(127);
	}
}

/* Pointer */
static void motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y)
{
	(void)d; (void)p; (void)t;
	px = wl_fixed_to_double(x);
	py = wl_fixed_to_double(y);
	if (focus && focus == menu.surface) {
		int h = (py - 4) / ITEM_H;
		if (h != hover) {
			hover = h;
			paint(&menu);
		}
	}
}
static void enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s,
		  wl_fixed_t x, wl_fixed_t y)
{
	(void)serial;
	focus = s;
	motion(d, p, 0, x, y);
}
static void leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s)
{
	(void)d; (void)p; (void)serial; (void)s;
	focus = NULL;
}
static void button(void *d, struct wl_pointer *p, uint32_t serial, uint32_t t,
		   uint32_t b, uint32_t state)
{
	(void)d; (void)p; (void)serial; (void)t;
	if (b != BTN_LEFT || state != WL_POINTER_BUTTON_STATE_PRESSED || !focus)
		return;
	if (focus == menu.surface) {
		int i = (py - 4) / ITEM_H;
		if (i >= 0 && i < N_ITEMS) {
			launch(items[i].cmd);
			toggle_menu();
			focus = NULL;
		}
	} else if (focus == bar.surface) {
		if (px < START_W) {
			toggle_menu();
			return;
		}
		int i = (px - START_W) / task_width(bar.w);
		if (i >= nwins)
			return;
		if (wins[i].active && !wins[i].minimized) {
			zwlr_foreign_toplevel_handle_v1_set_minimized(wins[i].handle);
		} else {
			zwlr_foreign_toplevel_handle_v1_unset_minimized(wins[i].handle);
			zwlr_foreign_toplevel_handle_v1_activate(wins[i].handle, seat);
		}
	}
}
static void axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v)
{ (void)d; (void)p; (void)t; (void)a; (void)v; }
static const struct wl_pointer_listener pointer_listener = { enter, leave, motion, button, axis };

/* Open windows */
static struct win *find(struct zwlr_foreign_toplevel_handle_v1 *h)
{
	for (int i = 0; i < nwins; i++)
		if (wins[i].handle == h)
			return &wins[i];
	return NULL;
}
static void w_title(void *d, struct zwlr_foreign_toplevel_handle_v1 *h, const char *title)
{
	(void)d;
	struct win *w = find(h);
	if (w)
		snprintf(w->title, sizeof w->title, "%s", title);
}
static void w_app_id(void *d, struct zwlr_foreign_toplevel_handle_v1 *h, const char *id)
{ (void)d; (void)h; (void)id; }
static void w_output(void *d, struct zwlr_foreign_toplevel_handle_v1 *h, struct wl_output *o)
{ (void)d; (void)h; (void)o; }
static void w_state(void *d, struct zwlr_foreign_toplevel_handle_v1 *h, struct wl_array *a)
{
	(void)d;
	struct win *w = find(h);
	uint32_t *s;
	if (!w)
		return;
	w->active = w->minimized = 0;
	wl_array_for_each(s, a) {
		if (*s == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED)
			w->active = 1;
		if (*s == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MINIMIZED)
			w->minimized = 1;
	}
}
static void w_done(void *d, struct zwlr_foreign_toplevel_handle_v1 *h) { (void)d; (void)h; dirty = 1; }
static void w_closed(void *d, struct zwlr_foreign_toplevel_handle_v1 *h)
{
	(void)d;
	struct win *w = find(h);
	if (w) {
		memmove(w, w + 1, (wins + nwins - w - 1) * sizeof *w);
		nwins--;
		dirty = 1;
	}
	zwlr_foreign_toplevel_handle_v1_destroy(h);
}
static void w_parent(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
		     struct zwlr_foreign_toplevel_handle_v1 *parent)
{ (void)d; (void)h; (void)parent; }
static const struct zwlr_foreign_toplevel_handle_v1_listener win_listener = {
	w_title, w_app_id, w_output, w_output, w_state, w_done, w_closed, w_parent
};
static void m_toplevel(void *d, struct zwlr_foreign_toplevel_manager_v1 *m,
		       struct zwlr_foreign_toplevel_handle_v1 *h)
{
	(void)d; (void)m;
	if (nwins < MAX_WIN) {
		wins[nwins] = (struct win){ .handle = h };
		nwins++;
	}
	zwlr_foreign_toplevel_handle_v1_add_listener(h, &win_listener, NULL);
}
static void m_finished(void *d, struct zwlr_foreign_toplevel_manager_v1 *m) { (void)d; (void)m; }
static const struct zwlr_foreign_toplevel_manager_v1_listener manager_listener = {
	m_toplevel, m_finished
};

static void global(void *d, struct wl_registry *r, uint32_t name, const char *i, uint32_t v)
{
	(void)d;
	if (!strcmp(i, wl_compositor_interface.name))
		compositor = wl_registry_bind(r, name, &wl_compositor_interface, 4);
	else if (!strcmp(i, wl_shm_interface.name))
		shm = wl_registry_bind(r, name, &wl_shm_interface, 1);
	else if (!strcmp(i, wl_seat_interface.name))
		seat = wl_registry_bind(r, name, &wl_seat_interface, 1);
	else if (!strcmp(i, zwlr_layer_shell_v1_interface.name))
		shell = wl_registry_bind(r, name, &zwlr_layer_shell_v1_interface, 1);
	else if (!strcmp(i, zwlr_foreign_toplevel_manager_v1_interface.name)) {
		manager = wl_registry_bind(r, name,
			&zwlr_foreign_toplevel_manager_v1_interface, v < 3 ? v : 3);
		zwlr_foreign_toplevel_manager_v1_add_listener(manager, &manager_listener, NULL);
	}
}
static void global_remove(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }
static const struct wl_registry_listener registry_listener = { global, global_remove };

int main(void)
{
	signal(SIGCHLD, SIG_IGN);
	display = wl_display_connect(NULL);
	if (!display)
		return 1;
	struct wl_registry *r = wl_display_get_registry(display);
	wl_registry_add_listener(r, &registry_listener, NULL);
	wl_display_roundtrip(display);
	if (!compositor || !shm || !seat || !shell || !manager)
		return 1;
	wl_pointer_add_listener(wl_seat_get_pointer(seat), &pointer_listener, NULL);

	bar.draw = draw_bar;
	menu.draw = draw_menu;
	mark.draw = draw_mark;
	create_panel(&bar, ZWLR_LAYER_SHELL_V1_LAYER_TOP,
		ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
		ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT, 0, BAR_H, BAR_H);
	wl_surface_commit(bar.surface);
	create_panel(&mark, ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY,
		ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
		270, 56, 0);
	zwlr_layer_surface_v1_set_margin(mark.layer, 0, 24, 24, 0);
	/* empty input region: clicks go straight through the watermark */
	struct wl_region *none = wl_compositor_create_region(compositor);
	wl_surface_set_input_region(mark.surface, none);
	wl_region_destroy(none);
	wl_surface_commit(mark.surface);

	struct pollfd pfd = { wl_display_get_fd(display), POLLIN, 0 };
	time_t minute = 0;
	for (;;) {
		if (time(NULL) / 60 != minute) {
			minute = time(NULL) / 60;
			dirty = 1;
		}
		if (dirty) {
			paint(&bar);
			dirty = 0;
		}
		if (wl_display_flush(display) < 0)
			return 1;
		if (poll(&pfd, 1, 1000) > 0) {
			if (wl_display_dispatch(display) < 0)
				return 1;
		}
	}
}
