/* Boot splash: draw the Pane logo straight onto the framebuffer. */
#include <cairo.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void)
{
	struct fb_var_screeninfo v;
	struct fb_fix_screeninfo f;
	int fd = open("/dev/fb0", O_RDWR);
	if (fd < 0 || ioctl(fd, FBIOGET_VSCREENINFO, &v) || ioctl(fd, FBIOGET_FSCREENINFO, &f) ||
	    v.bits_per_pixel != 32)
		return 1;
	size_t len = (size_t)f.line_length * v.yres;
	unsigned char *fb = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (fb == MAP_FAILED)
		return 1;
	cairo_surface_t *s = cairo_image_surface_create_for_data(fb, CAIRO_FORMAT_RGB24,
		v.xres, v.yres, f.line_length);
	cairo_t *cr = cairo_create(s);
	cairo_set_source_rgb(cr, 0, 0, 0);
	cairo_paint(cr);

	/* one glossy pane of glass, cracked */
	double cx = v.xres / 2.0, cy = v.yres / 2.0 - 40;
	cairo_pattern_t *p = cairo_pattern_create_linear(cx - 65, cy - 65, cx + 65, cy + 65);
	cairo_pattern_add_color_stop_rgb(p, 0, .70, .97, .60);
	cairo_pattern_add_color_stop_rgb(p, 1, .06, .48, .20);
	cairo_set_source(cr, p);
	cairo_arc(cr, cx - 47, cy - 47, 18, 3.14159, 4.71239);
	cairo_arc(cr, cx + 47, cy - 47, 18, 4.71239, 6.28318);
	cairo_arc(cr, cx + 47, cy + 47, 18, 0, 1.5708);
	cairo_arc(cr, cx - 47, cy + 47, 18, 1.5708, 3.14159);
	cairo_close_path(cr);
	cairo_fill(cr);
	cairo_pattern_destroy(p);

	/* the crack: branches from a point of impact */
	static const double crack[][6] = {
		{-8, 16, -30, -20, 65, -18}, {4, 32, 10, 65, 26, 46},
		{34, -6, 48, -34, 65, -44}, {-30, 40, -65, 36, -44, 14},
		{-6, -8, 2, -34, -16, -65},
	};
	cairo_set_source_rgba(cr, 0, 0, 0, .8);
	cairo_set_line_width(cr, 2.5);
	for (unsigned i = 0; i < sizeof crack / sizeof *crack; i++) {
		cairo_move_to(cr, cx + 12, cy + 8);
		cairo_line_to(cr, cx + crack[i][0], cy + crack[i][1]);
		cairo_line_to(cr, cx + crack[i][4], cy + crack[i][5]);
		cairo_stroke(cr);
	}

	cairo_text_extents_t e;
	cairo_select_font_face(cr, "DejaVu Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
	cairo_set_font_size(cr, 42);
	cairo_text_extents(cr, "Pane", &e);
	cairo_set_source_rgb(cr, 1, 1, 1);
	cairo_move_to(cr, cx - e.width / 2 - e.x_bearing, cy + 135);
	cairo_show_text(cr, "Pane");
	cairo_destroy(cr);
	cairo_surface_destroy(s);
	return 0;
}
