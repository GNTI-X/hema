#include <cairo.h>
#include <pango/pangocairo.h>
#include <librsvg/rsvg.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <fontconfig/fontconfig.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define HEMA_MAX_SURFACES 64
#define HEMA_MAX_SPRITES 128

typedef struct {
    int in_use;
    int32_t logical_w;
    int32_t logical_h;
    int32_t supersample;
    int32_t pixel_w;
    int32_t pixel_h;
    cairo_surface_t* surface;
    cairo_t* cr;
} HemaSurface;

typedef struct {
    int in_use;
    char path[512];
    int32_t w;
    int32_t h;
    cairo_surface_t* surface;
} HemaSprite;

static HemaSurface g_surfaces[HEMA_MAX_SURFACES];
static HemaSprite g_sprites[HEMA_MAX_SPRITES];
static int g_fonts_initialized = 0;

int32_t hema_register_font_dir(const uint8_t* path, uint64_t path_len) {
    if (!path || path_len == 0 || path_len >= 511) return -1;
    char cpath[512];
    memcpy(cpath, path, path_len);
    cpath[path_len] = '\0';
    FcBool ok = FcConfigAppFontAddDir(FcConfigGetCurrent(), (const FcChar8*)cpath);
    return ok ? 0 : -2;
}

static void hema_ensure_bundled_fonts(void) {
    if (g_fonts_initialized) return;
    g_fonts_initialized = 1;
    const char* assets_dir = getenv("HEMA_ASSETS_DIR");
    if (assets_dir && assets_dir[0] != '\0') {
        char fdir[1024];
        snprintf(fdir, sizeof(fdir), "%s/fonts", assets_dir);
        if (FcConfigAppFontAddDir(FcConfigGetCurrent(), (const FcChar8*)fdir)) return;
    }
    FcConfigAppFontAddDir(FcConfigGetCurrent(), (const FcChar8*)"assets/fonts");
}

static void hema_apply_smooth_font_options(cairo_t* cr, PangoLayout* layout) {
    cairo_font_options_t* opts = cairo_font_options_create();
    cairo_font_options_set_antialias(opts, CAIRO_ANTIALIAS_BEST);
    cairo_font_options_set_hint_style(opts, CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_hint_metrics(opts, CAIRO_HINT_METRICS_OFF);
    cairo_set_font_options(cr, opts);
    if (layout) {
        PangoContext* ctx = pango_layout_get_context(layout);
        pango_cairo_context_set_font_options(ctx, opts);
        pango_cairo_context_set_resolution(ctx, 96.0);
        pango_layout_context_changed(layout);
    }
    cairo_font_options_destroy(opts);
}

/* Resolves semantic Hema studio font presets (@display, @syne, @grotesk, @serif, @mono, @ui, @hand) */
static char* hema_resolve_font_desc(const uint8_t* font_desc, uint64_t font_len) {
    char* raw = (char*)malloc(font_len + 1);
    if (!raw) return NULL;
    memcpy(raw, font_desc, font_len);
    raw[font_len] = '\0';

    if (raw[0] != '@') {
        return raw;
    }

    const char* rest = strchr(raw, ' ');
    const char* suffix = rest ? rest : " 24";
    size_t key_len = rest ? (size_t)(rest - raw) : strlen(raw);
    const char* family = "Inter Display Bold";

    if (key_len == 8 && strncmp(raw, "@display", 8) == 0) {
        family = "Inter Display Black";
    } else if (key_len == 13 && strncmp(raw, "@display-bold", 13) == 0) {
        family = "Inter Display Bold";
    } else if (key_len == 5 && strncmp(raw, "@syne", 5) == 0) {
        family = "Syne Bold";
    } else if (key_len == 8 && strncmp(raw, "@grotesk", 8) == 0) {
        family = "Space Grotesk Bold";
    } else if (key_len == 12 && strncmp(raw, "@grotesk-reg", 12) == 0) {
        family = "Space Grotesk";
    } else if (key_len == 3 && strncmp(raw, "@ui", 3) == 0) {
        family = "Plus Jakarta Sans Bold";
    } else if (key_len == 7 && strncmp(raw, "@ui-reg", 7) == 0) {
        family = "Plus Jakarta Sans";
    } else if (key_len == 6 && strncmp(raw, "@serif", 6) == 0) {
        family = "Playfair Display Bold Italic";
    } else if (key_len == 11 && strncmp(raw, "@serif-bold", 11) == 0) {
        family = "Playfair Display Bold";
    } else if (key_len == 5 && strncmp(raw, "@mono", 5) == 0) {
        family = "Roboto Mono Bold";
    } else if (key_len == 9 && strncmp(raw, "@mono-reg", 9) == 0) {
        family = "Roboto Mono";
    } else if (key_len == 5 && strncmp(raw, "@hand", 5) == 0) {
        family = "Caveat Bold";
    }

    size_t out_len = strlen(family) + strlen(suffix) + 1;
    char* out = (char*)malloc(out_len);
    if (out) {
        snprintf(out, out_len, "%s%s", family, suffix);
    }
    free(raw);
    return out;
}

/* Apply tracking to all characters EXCEPT the final character so centered text never shifts left */
static void hema_apply_tracking(PangoLayout* layout, const uint8_t* text, uint64_t text_len, double tracking_px) {
    if (fabs(tracking_px) <= 0.01 || text_len <= 1) return;
    /* Find start byte of last UTF-8 codepoint */
    uint64_t end_byte = text_len - 1;
    while (end_byte > 0 && (text[end_byte] & 0xC0) == 0x80) {
        end_byte--;
    }
    if (end_byte == 0) return;
    PangoAttrList* attrs = pango_attr_list_new();
    PangoAttribute* ls = pango_attr_letter_spacing_new((int)round(tracking_px * PANGO_SCALE));
    ls->start_index = 0;
    ls->end_index = (guint)end_byte;
    pango_attr_list_insert(attrs, ls);
    pango_layout_set_attributes(layout, attrs);
    pango_attr_list_unref(attrs);
}

/* Internal accessor used by hema_encoder.c */
int hema_internal_get_surface_pixels(
    int32_t handle,
    uint8_t** out_data,
    int32_t* out_w,
    int32_t* out_h,
    int32_t* out_stride
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) {
        return -1;
    }
    cairo_surface_flush(g_surfaces[handle].surface);
    *out_data = cairo_image_surface_get_data(g_surfaces[handle].surface);
    *out_w = g_surfaces[handle].pixel_w;
    *out_h = g_surfaces[handle].pixel_h;
    *out_stride = cairo_image_surface_get_stride(g_surfaces[handle].surface);
    return 0;
}

uint64_t hema_wall_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000ULL);
}

int32_t hema_surface_create(int32_t width, int32_t height, int32_t supersample) {
    if (width <= 0 || height <= 0) return -1;
    if (supersample < 1) supersample = 1;
    if (supersample > 2) supersample = 2;

    int32_t slot = -1;
    for (int32_t i = 0; i < HEMA_MAX_SURFACES; i++) {
        if (!g_surfaces[i].in_use) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return -2;

    int32_t pw = width * supersample;
    int32_t ph = height * supersample;
    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
    if (cairo_surface_status(surf) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(surf);
        return -3;
    }
    cairo_t* cr = cairo_create(surf);
    if (cairo_status(cr) != CAIRO_STATUS_SUCCESS) {
        cairo_destroy(cr);
        cairo_surface_destroy(surf);
        return -4;
    }

    hema_ensure_bundled_fonts();
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_BEST);
    hema_apply_smooth_font_options(cr, NULL);
    if (supersample > 1) {
        cairo_scale(cr, (double)supersample, (double)supersample);
    }

    g_surfaces[slot].in_use = 1;
    g_surfaces[slot].logical_w = width;
    g_surfaces[slot].logical_h = height;
    g_surfaces[slot].supersample = supersample;
    g_surfaces[slot].pixel_w = pw;
    g_surfaces[slot].pixel_h = ph;
    g_surfaces[slot].surface = surf;
    g_surfaces[slot].cr = cr;
    return slot;
}

int32_t hema_surface_destroy(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) {
        return -1;
    }
    cairo_destroy(g_surfaces[handle].cr);
    cairo_surface_destroy(g_surfaces[handle].surface);
    memset(&g_surfaces[handle], 0, sizeof(HemaSurface));
    return 0;
}

int32_t hema_surface_clear(int32_t handle, double r, double g, double b, double a) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_paint(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_surface_blit(int32_t dst_handle, int32_t src_handle, double x, double y, double alpha) {
    if (dst_handle < 0 || dst_handle >= HEMA_MAX_SURFACES || !g_surfaces[dst_handle].in_use) return -1;
    if (src_handle < 0 || src_handle >= HEMA_MAX_SURFACES || !g_surfaces[src_handle].in_use) return -1;

    cairo_t* cr = g_surfaces[dst_handle].cr;
    HemaSurface* src = &g_surfaces[src_handle];
    cairo_save(cr);
    cairo_translate(cr, x, y);
    if (src->supersample > 1) {
        double inv = 1.0 / (double)src->supersample;
        cairo_scale(cr, inv, inv);
    }
    cairo_set_source_surface(cr, src->surface, 0.0, 0.0);
    cairo_paint_with_alpha(cr, alpha);
    cairo_restore(cr);
    return 0;
}

static void hema_rounded_rect_path(cairo_t* cr, double x, double y, double w, double h, double radius) {
    if (radius <= 0.0) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    double max_r = (w < h ? w : h) * 0.5;
    if (radius > max_r) radius = max_r;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - radius, y + radius, radius, -M_PI * 0.5, 0.0);
    cairo_arc(cr, x + w - radius, y + h - radius, radius, 0.0, M_PI * 0.5);
    cairo_arc(cr, x + radius, y + h - radius, radius, M_PI * 0.5, M_PI);
    cairo_arc(cr, x + radius, y + radius, radius, M_PI, M_PI * 1.5);
    cairo_close_path(cr);
}

int32_t hema_save(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_save(g_surfaces[handle].cr);
    return 0;
}

int32_t hema_restore(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_restore(g_surfaces[handle].cr);
    return 0;
}

int32_t hema_translate(int32_t handle, double x, double y) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_translate(g_surfaces[handle].cr, x, y);
    return 0;
}

int32_t hema_rotate(int32_t handle, double radians) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_rotate(g_surfaces[handle].cr, radians);
    return 0;
}

int32_t hema_scale(int32_t handle, double sx, double sy) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_scale(g_surfaces[handle].cr, sx, sy);
    return 0;
}

int32_t hema_clip_rect(int32_t handle, double x, double y, double w, double h, double radius) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_clip(cr);
    return 0;
}

int32_t hema_fill_rect(
    int32_t handle, double x, double y, double w, double h, double radius,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_fill(cr);
    return 0;
}

int32_t hema_stroke_rect(
    int32_t handle, double x, double y, double w, double h, double radius,
    double line_w, double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, line_w);
    cairo_stroke(cr);
    return 0;
}

int32_t hema_draw_dashed_rect(
    int32_t handle, double x, double y, double w, double h, double radius,
    double line_w, double dash_len, double gap_len,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    double dashes[2] = { dash_len > 1.0 ? dash_len : 6.0, gap_len > 1.0 ? gap_len : 6.0 };
    cairo_set_dash(cr, dashes, 2, 0.0);
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, line_w);
    cairo_stroke(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_fill_linear_gradient(
    int32_t handle, double x, double y, double w, double h, double radius,
    double x0, double y0, double x1, double y1,
    double r0, double g0, double b0, double a0,
    double r1, double g1, double b1, double a1
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_pattern_t* pat = cairo_pattern_create_linear(x0, y0, x1, y1);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, r0, g0, b0, a0);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r1, g1, b1, a1);
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_set_source(cr, pat);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);
    return 0;
}

int32_t hema_fill_radial_glow(
    int32_t handle, double cx, double cy, double r_in, double r_out,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_pattern_t* pat = cairo_pattern_create_radial(cx, cy, r_in, cx, cy, r_out);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r, g, b, 0.0);
    cairo_set_source(cr, pat);
    cairo_arc(cr, cx, cy, r_out, 0.0, M_PI * 2.0);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);
    return 0;
}

int32_t hema_fill_circle(
    int32_t handle, double cx, double cy, double radius,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_arc(cr, cx, cy, radius, 0.0, M_PI * 2.0);
    cairo_fill(cr);
    return 0;
}

int32_t hema_draw_line(
    int32_t handle, double x0, double y0, double x1, double y1, double line_w,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, line_w);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(cr, x0, y0);
    cairo_line_to(cr, x1, y1);
    cairo_stroke(cr);
    return 0;
}

int32_t hema_draw_grid(
    int32_t handle, double spacing, double line_w,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (spacing < 4.0) spacing = 4.0;
    HemaSurface* s = &g_surfaces[handle];
    cairo_t* cr = s->cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, line_w);
    for (double x = 0.0; x <= (double)s->logical_w; x += spacing) {
        cairo_move_to(cr, x, 0.0);
        cairo_line_to(cr, x, (double)s->logical_h);
    }
    for (double y = 0.0; y <= (double)s->logical_h; y += spacing) {
        cairo_move_to(cr, 0.0, y);
        cairo_line_to(cr, (double)s->logical_w, y);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_draw_dot_grid(
    int32_t handle, double spacing, double dot_r,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (spacing < 8.0) spacing = 8.0;
    HemaSurface* s = &g_surfaces[handle];
    cairo_t* cr = s->cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    for (double y = spacing * 0.5; y < (double)s->logical_h; y += spacing) {
        for (double x = spacing * 0.5; x < (double)s->logical_w; x += spacing) {
            cairo_new_sub_path(cr);
            cairo_arc(cr, x, y, dot_r, 0.0, M_PI * 2.0);
        }
    }
    cairo_fill(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_draw_window_shadow(int32_t handle, double t_s) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    HemaSurface* s = &g_surfaces[handle];
    cairo_t* cr = s->cr;
    double w = (double)s->logical_w;
    double h = (double)s->logical_h;
    double drift = sin(t_s * 0.6) * 24.0;

    cairo_save(cr);
    /* Soft diagonal architectural window-light shadow bands */
    cairo_translate(cr, w * 0.5 + drift, h * 0.5);
    cairo_rotate(cr, -0.48);
    for (int i = -3; i <= 3; i++) {
        double y = (double)i * 290.0;
        cairo_pattern_t* pat = cairo_pattern_create_linear(0.0, y, 0.0, y + 150.0);
        cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.08, 0.10, 0.16, 0.0);
        cairo_pattern_add_color_stop_rgba(pat, 0.45, 0.08, 0.10, 0.16, 0.048);
        cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.08, 0.10, 0.16, 0.0);
        cairo_set_source(cr, pat);
        cairo_rectangle(cr, -w * 1.2, y, w * 2.4, 150.0);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);
    }
    cairo_restore(cr);
    return 0;
}

int32_t hema_draw_sparkle(
    int32_t handle, double cx, double cy, double radius,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    double inner = radius * 0.22;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, cx, cy - radius);
    cairo_curve_to(cr, cx + inner * 0.25, cy - inner, cx + inner, cy - inner * 0.25, cx + radius, cy);
    cairo_curve_to(cr, cx + inner, cy + inner * 0.25, cx + inner * 0.25, cy + inner, cx, cy + radius);
    cairo_curve_to(cr, cx - inner * 0.25, cy + inner, cx - inner, cy + inner * 0.25, cx - radius, cy);
    cairo_curve_to(cr, cx - inner, cy - inner * 0.25, cx - inner * 0.25, cy - inner, cx, cy - radius);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_draw_cursor(
    int32_t handle, double x, double y, double scale, double click_pulse,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_translate(cr, x, y);

    /* Optional click ripple ring */
    if (click_pulse > 0.01 && click_pulse < 0.99) {
        double rr = 10.0 + click_pulse * 46.0;
        double ra = (1.0 - click_pulse) * 0.65 * a;
        cairo_set_source_rgba(cr, r, g, b, ra);
        cairo_set_line_width(cr, 3.0);
        cairo_arc(cr, 0.0, 0.0, rr, 0.0, M_PI * 2.0);
        cairo_stroke(cr);
    }

    cairo_scale(cr, scale, scale);
    /* Crisp classic vector arrow pointer anchored at tip (0,0) */
    cairo_move_to(cr, 0.0, 0.0);
    cairo_line_to(cr, 0.0, 34.0);
    cairo_line_to(cr, 9.5, 25.5);
    cairo_line_to(cr, 16.0, 39.0);
    cairo_line_to(cr, 22.0, 36.0);
    cairo_line_to(cr, 15.5, 22.5);
    cairo_line_to(cr, 27.0, 22.5);
    cairo_close_path(cr);

    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, a * 0.95);
    cairo_set_line_width(cr, 2.2);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_stroke(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_draw_curved_ribbon(
    int32_t handle,
    double x0, double y0, double cx1, double cy1,
    double cx2, double cy2, double x1, double y1,
    double width, double progress,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (progress <= 0.001) return 0;
    if (progress > 1.0) progress = 1.0;

    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, width);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    const int steps = 72;
    int max_step = (int)ceil((double)steps * progress);
    if (max_step < 1) max_step = 1;
    cairo_move_to(cr, x0, y0);
    for (int i = 1; i <= max_step; i++) {
        double t = (double)i / (double)steps;
        if (t > progress) t = progress;
        double u = 1.0 - t;
        double px = u*u*u*x0 + 3.0*u*u*t*cx1 + 3.0*u*t*t*cx2 + t*t*t*x1;
        double py = u*u*u*y0 + 3.0*u*u*t*cy1 + 3.0*u*t*t*cy2 + t*t*t*y1;
        cairo_line_to(cr, px, py);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
    return 0;
}

int32_t hema_draw_text(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double x, double y, double max_w, int32_t align,
    double r, double g, double b, double a,
    double tracking_px, double shadow_alpha
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!text || text_len == 0) return 0;

    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, (const char*)text, (int)text_len);

    if (max_w > 0.0) {
        pango_layout_set_width(layout, (int)round(max_w * PANGO_SCALE));
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }
    if (align == 1) {
        pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);
    } else if (align == 2) {
        pango_layout_set_alignment(layout, PANGO_ALIGN_RIGHT);
    } else {
        pango_layout_set_alignment(layout, PANGO_ALIGN_LEFT);
    }

    hema_apply_tracking(layout, text, text_len, tracking_px);

    double draw_x = x;
    if (max_w <= 0.0 && align != 0) {
        PangoRectangle ink, logical;
        pango_layout_get_extents(layout, &ink, &logical);
        double ink_x = (double)ink.x / (double)PANGO_SCALE;
        double ink_w = (double)ink.width / (double)PANGO_SCALE;
        if (align == 1) draw_x = x - (ink_x + ink_w * 0.5);
        else if (align == 2) draw_x = x - (ink_x + ink_w);
    }

    if (shadow_alpha > 0.001) {
        cairo_save(cr);
        cairo_move_to(cr, draw_x + 2.0, y + 3.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, shadow_alpha * a);
        pango_cairo_layout_path(cr, layout); cairo_fill(cr);
        cairo_restore(cr);
    }

    cairo_save(cr);
    cairo_move_to(cr, draw_x, y);
    cairo_set_source_rgba(cr, r, g, b, a);
    pango_cairo_layout_path(cr, layout); cairo_fill(cr);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

/* True sub-pixel optical centering: places the exact visual ink center at (cx, cy) */
int32_t hema_draw_text_centered(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double cx, double cy, double max_w,
    double r, double g, double b, double a,
    double tracking_px, double shadow_alpha
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!text || text_len == 0) return 0;

    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, (const char*)text, (int)text_len);

    if (max_w > 0.0) {
        pango_layout_set_width(layout, (int)round(max_w * PANGO_SCALE));
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }
    pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);
    hema_apply_tracking(layout, text, text_len, tracking_px);

    PangoRectangle ink, logical;
    pango_layout_get_extents(layout, &ink, &logical);
    double ink_cx = ((double)ink.x + (double)ink.width * 0.5) / (double)PANGO_SCALE;
    double ink_cy = ((double)ink.y + (double)ink.height * 0.5) / (double)PANGO_SCALE;

    double draw_x = cx - ink_cx;
    double draw_y = cy - ink_cy;

    if (shadow_alpha > 0.001) {
        cairo_save(cr);
        cairo_move_to(cr, draw_x + 2.0, draw_y + 3.0);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, shadow_alpha * a);
        pango_cairo_layout_path(cr, layout); cairo_fill(cr);
        cairo_restore(cr);
    }

    cairo_save(cr);
    cairo_move_to(cr, draw_x, draw_y);
    cairo_set_source_rgba(cr, r, g, b, a);
    pango_cairo_layout_path(cr, layout); cairo_fill(cr);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

int32_t hema_draw_text_outlined(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double x, double y, double max_w, int32_t align,
    double stroke_w, double r, double g, double b, double a,
    double tracking_px
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!text || text_len == 0) return 0;

    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, (const char*)text, (int)text_len);

    if (max_w > 0.0) {
        pango_layout_set_width(layout, (int)round(max_w * PANGO_SCALE));
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }
    if (align == 1) pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);
    else if (align == 2) pango_layout_set_alignment(layout, PANGO_ALIGN_RIGHT);
    else pango_layout_set_alignment(layout, PANGO_ALIGN_LEFT);

    hema_apply_tracking(layout, text, text_len, tracking_px);

    cairo_save(cr);
    cairo_move_to(cr, x, y);
    pango_cairo_layout_path(cr, layout);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, stroke_w);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_stroke(cr);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

int32_t hema_draw_ring_text(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double cx, double cy, double radius, double start_ang,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!text || text_len == 0) return 0;

    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);

    double step = (2.0 * M_PI) / (double)text_len;
    cairo_set_source_rgba(cr, r, g, b, a);

    for (uint64_t i = 0; i < text_len; i++) {
        char ch[2] = { (char)text[i], '\0' };
        if (ch[0] == ' ') continue;
        pango_layout_set_text(layout, ch, 1);
        PangoRectangle ink, logical;
        pango_layout_get_extents(layout, &ink, &logical);
        double lcx = ((double)logical.x + (double)logical.width * 0.5) / (double)PANGO_SCALE;
        double lcy = ((double)logical.y + (double)logical.height * 0.5) / (double)PANGO_SCALE;

        double ang = start_ang + (double)i * step;
        double px = cx + cos(ang) * radius;
        double py = cy + sin(ang) * radius;

        cairo_save(cr);
        cairo_translate(cr, px, py);
        cairo_rotate(cr, ang + M_PI * 0.5);
        cairo_move_to(cr, -lcx, -lcy);
        pango_cairo_layout_path(cr, layout); cairo_fill(cr);
        cairo_restore(cr);
    }

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

int32_t hema_measure_text(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double max_w,
    double* out_wh2
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!out_wh2) return -2;

    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -3;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, (const char*)text, (int)text_len);
    if (max_w > 0.0) {
        pango_layout_set_width(layout, (int)round(max_w * PANGO_SCALE));
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }

    PangoRectangle ink, logical;
    pango_layout_get_extents(layout, &ink, &logical);
    out_wh2[0] = (double)ink.width / (double)PANGO_SCALE;
    out_wh2[1] = (double)ink.height / (double)PANGO_SCALE;

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

/* Sub-pixel ink bounding box measurement for Hema Doctor & exact layout */
int32_t hema_measure_text_extents(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double max_w, double tracking_px,
    double* out_xywh4
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!out_xywh4) return -2;

    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -3;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, (const char*)text, (int)text_len);
    if (max_w > 0.0) {
        pango_layout_set_width(layout, (int)round(max_w * PANGO_SCALE));
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }
    hema_apply_tracking(layout, text, text_len, tracking_px);

    PangoRectangle ink, logical;
    pango_layout_get_extents(layout, &ink, &logical);
    out_xywh4[0] = (double)ink.x / (double)PANGO_SCALE;
    out_xywh4[1] = (double)ink.y / (double)PANGO_SCALE;
    out_xywh4[2] = (double)ink.width / (double)PANGO_SCALE;
    out_xywh4[3] = (double)ink.height / (double)PANGO_SCALE;

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

int32_t hema_draw_svg_file(
    int32_t handle,
    const uint8_t* path, uint64_t path_len,
    double x, double y, double w, double h, double alpha
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    char* cpath = (char*)malloc(path_len + 1);
    if (!cpath) return -2;
    memcpy(cpath, path, path_len);
    cpath[path_len] = '\0';

    GError* err = NULL;
    RsvgHandle* rsvg = rsvg_handle_new_from_file(cpath, &err);
    free(cpath);
    if (!rsvg) {
        if (err) g_error_free(err);
        return -3;
    }

    cairo_t* cr = g_surfaces[handle].cr;
    RsvgRectangle viewport = { x, y, w, h };
    cairo_save(cr);
    if (alpha < 0.999) {
        cairo_push_group(cr);
        rsvg_handle_render_document(rsvg, cr, &viewport, &err);
        cairo_pop_group_to_source(cr);
        cairo_paint_with_alpha(cr, alpha);
    } else {
        rsvg_handle_render_document(rsvg, cr, &viewport, &err);
    }
    cairo_restore(cr);
    if (err) g_error_free(err);
    g_object_unref(rsvg);
    return 0;
}

/* Cached PNG sprite loader for photorealistic cutout hands and brand assets */
int32_t hema_load_png(const uint8_t* path, uint64_t path_len) {
    if (!path || path_len == 0 || path_len >= 511) return -1;
    char cpath[512];
    memcpy(cpath, path, path_len);
    cpath[path_len] = '\0';

    for (int32_t i = 0; i < HEMA_MAX_SPRITES; i++) {
        if (g_sprites[i].in_use && strcmp(g_sprites[i].path, cpath) == 0) {
            return i;
        }
    }

    int32_t slot = -1;
    for (int32_t i = 0; i < HEMA_MAX_SPRITES; i++) {
        if (!g_sprites[i].in_use) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return -2;

    cairo_surface_t* s = cairo_image_surface_create_from_png(cpath);
    if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(s);
        return -3;
    }

    g_sprites[slot].in_use = 1;
    strcpy(g_sprites[slot].path, cpath);
    g_sprites[slot].w = cairo_image_surface_get_width(s);
    g_sprites[slot].h = cairo_image_surface_get_height(s);
    g_sprites[slot].surface = s;
    return slot;
}

int32_t hema_draw_doodle_hand_png(
    int32_t handle,
    int32_t sprite_id,
    double nib_x, double nib_y,
    double hotspot_x, double hotspot_y,
    double angle_rad, double lift_progress, double hand_scale
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (sprite_id < 0 || sprite_id >= HEMA_MAX_SPRITES || !g_sprites[sprite_id].in_use) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    cairo_surface_t* spr = g_sprites[sprite_id].surface;

    double lift = lift_progress;
    if (lift < 0.0) lift = 0.0;
    if (lift > 1.0) lift = 1.0;

    double sc = hand_scale * (1.0 + 0.045 * lift);
    double shadow_dx = 12.0 + 18.0 * lift;
    double shadow_dy = 16.0 + 22.0 * lift;
    double shadow_alpha = 0.20 - 0.08 * lift;

    /* 1. True silhouette drop-shadow onto whiteboard */
    cairo_save(cr);
    cairo_translate(cr, nib_x + shadow_dx, nib_y + shadow_dy);
    cairo_rotate(cr, angle_rad);
    cairo_scale(cr, sc, sc);
    cairo_set_source_rgba(cr, 0.04, 0.06, 0.12, shadow_alpha);
    cairo_mask_surface(cr, spr, -hotspot_x, -hotspot_y);
    cairo_restore(cr);

    /* 2. Studio cutout hand anchored with exact nib hotspot at (nib_x, nib_y) */
    cairo_save(cr);
    cairo_translate(cr, nib_x, nib_y);
    cairo_rotate(cr, angle_rad);
    cairo_scale(cr, sc, sc);
    cairo_set_source_surface(cr, spr, -hotspot_x, -hotspot_y);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
    cairo_paint(cr);
    cairo_restore(cr);
    return 0;
}

/* Progressive whiteboard doodle stroke renderer */
int32_t hema_draw_doodle_polyline(
    int32_t handle,
    const double* pts_xy, uint64_t n_pts,
    double stroke_w, double r, double g, double b, double a,
    double max_arc_len
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!pts_xy || n_pts < 2 || max_arc_len <= 0.0) return 0;

    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, stroke_w);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    double drawn = 0.0;
    cairo_move_to(cr, pts_xy[0], pts_xy[1]);
    if (n_pts == 2) {
        double x0 = pts_xy[0], y0 = pts_xy[1];
        double x1 = pts_xy[2], y1 = pts_xy[3];
        double seg = hypot(x1 - x0, y1 - y0);
        double frac = (seg > 1e-6) ? (max_arc_len / seg) : 1.0;
        if (frac > 1.0) frac = 1.0;
        cairo_line_to(cr, x0 + (x1 - x0) * frac, y0 + (y1 - y0) * frac);
    } else {
        /* Smooth C1 Catmull-Rom -> cubic Bezier progressive curve rendering */
        for (uint64_t i = 0; i + 1 < n_pts; i++) {
            double x1 = pts_xy[i * 2];
            double y1 = pts_xy[i * 2 + 1];
            double x2 = pts_xy[(i + 1) * 2];
            double y2 = pts_xy[(i + 1) * 2 + 1];
            double seg = hypot(x2 - x1, y2 - y1);

            uint64_t i0 = (i > 0) ? (i - 1) : 0;
            uint64_t i3 = (i + 2 < n_pts) ? (i + 2) : (n_pts - 1);
            double x0 = pts_xy[i0 * 2], y0 = pts_xy[i0 * 2 + 1];
            double x3 = pts_xy[i3 * 2], y3 = pts_xy[i3 * 2 + 1];

            /* Centripetal-damped Catmull-Rom tangents (zero overshoot on sharp corners) */
            double c1x = x1 + (x2 - x0) / 6.0;
            double c1y = y1 + (y2 - y0) / 6.0;
            double c2x = x2 - (x3 - x1) / 6.0;
            double c2y = y2 - (y3 - y1) / 6.0;

            if (drawn + seg <= max_arc_len) {
                cairo_curve_to(cr, c1x, c1y, c2x, c2y, x2, y2);
                drawn += seg;
            } else {
                double rem = max_arc_len - drawn;
                if (seg > 1e-6 && rem > 0.0) {
                    double t = rem / seg;
                    if (t > 1.0) t = 1.0;
                    /* De Casteljau split of cubic Bezier [0, t] */
                    double p01x = x1 + (c1x - x1) * t;
                    double p01y = y1 + (c1y - y1) * t;
                    double p12x = c1x + (c2x - c1x) * t;
                    double p12y = c1y + (c2y - c1y) * t;
                    double p23x = c2x + (x2 - c2x) * t;
                    double p23y = c2y + (y2 - c2y) * t;
                    double p012x = p01x + (p12x - p01x) * t;
                    double p012y = p01y + (p12y - p01y) * t;
                    double p123x = p12x + (p23x - p12x) * t;
                    double p123y = p12y + (p23y - p12y) * t;
                    double ex = p012x + (p123x - p012x) * t;
                    double ey = p012y + (p123y - p012y) * t;
                    cairo_curve_to(cr, p01x, p01y, p012x, p012y, ex, ey);
                }
                break;
            }
        }
    }
    cairo_stroke(cr);
    cairo_restore(cr);
    return 0;
}

/* Procedural fallback drawing hand (used only if studio PNG hand asset is absent) */
int32_t hema_draw_doodle_hand(
    int32_t handle,
    double nib_x, double nib_y,
    double angle_rad, double lift_progress,
    int32_t tool_type, int32_t is_eraser
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;

    double lift = lift_progress;
    if (lift < 0.0) lift = 0.0;
    if (lift > 1.0) lift = 1.0;

    double scale = 1.0 + 0.055 * lift;
    double shadow_dx = 10.0 + 18.0 * lift;
    double shadow_dy = 14.0 + 22.0 * lift;
    double shadow_alpha = 0.24 - 0.09 * lift;

    cairo_save(cr);
    cairo_translate(cr, nib_x, nib_y);
    cairo_rotate(cr, angle_rad);
    cairo_scale(cr, scale, scale);

    cairo_save(cr);
    cairo_translate(cr, shadow_dx, shadow_dy);
    cairo_set_source_rgba(cr, 0.05, 0.07, 0.12, shadow_alpha);
    if (is_eraser) {
        hema_rounded_rect_path(cr, -45.0, -25.0, 125.0, 62.0, 14.0);
        cairo_fill(cr);
    } else {
        cairo_move_to(cr, 4.0, 4.0);
        cairo_line_to(cr, 155.0, 130.0);
        cairo_line_to(cr, 250.0, 290.0);
        cairo_line_to(cr, 165.0, 330.0);
        cairo_line_to(cr, 52.0, 148.0);
        cairo_close_path(cr);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    if (is_eraser) {
        hema_rounded_rect_path(cr, -48.0, -28.0, 128.0, 64.0, 12.0);
        cairo_set_source_rgba(cr, 0.14, 0.17, 0.23, 1.0);
        cairo_fill(cr);
        hema_rounded_rect_path(cr, -44.0, -24.0, 120.0, 50.0, 10.0);
        cairo_set_source_rgba(cr, 0.25, 0.31, 0.42, 1.0);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.87, 0.67, 0.54, 1.0);
        hema_rounded_rect_path(cr, -12.0, -8.0, 118.0, 96.0, 36.0);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.11, 0.14, 0.21, 1.0);
        hema_rounded_rect_path(cr, 65.0, 62.0, 160.0, 190.0, 18.0);
        cairo_fill(cr);
    } else {
        cairo_move_to(cr, 0.0, 0.0);
        cairo_line_to(cr, 13.0, 7.0);
        cairo_line_to(cr, 7.0, 14.0);
        cairo_close_path(cr);
        if (tool_type == 1) {
            cairo_set_source_rgba(cr, 0.94, 0.94, 0.92, 1.0);
        } else {
            cairo_set_source_rgba(cr, 0.09, 0.11, 0.15, 1.0);
        }
        cairo_fill(cr);

        cairo_save(cr);
        cairo_rotate(cr, 0.72);
        hema_rounded_rect_path(cr, 12.0, -7.5, 22.0, 15.0, 3.0);
        cairo_set_source_rgba(cr, 0.18, 0.21, 0.28, 1.0);
        cairo_fill(cr);
        hema_rounded_rect_path(cr, 32.0, -10.5, 145.0, 21.0, 6.0);
        cairo_set_source_rgba(cr, 0.96, 0.97, 0.99, 1.0);
        cairo_fill(cr);
        hema_rounded_rect_path(cr, 52.0, -6.5, 72.0, 13.0, 3.0);
        cairo_set_source_rgba(cr, 0.78, 0.11, 0.22, 1.0);
        cairo_fill(cr);
        cairo_restore(cr);

        cairo_set_source_rgba(cr, 0.86, 0.66, 0.53, 1.0);
        hema_rounded_rect_path(cr, 34.0, 56.0, 96.0, 74.0, 28.0);
        cairo_fill(cr);
    }

    cairo_restore(cr);
    return 0;
}

/* 160x90 indexed-color Bayer 4x4 retro demoscene framebuffer */
int32_t hema_draw_bayer_retro(int32_t handle, double time_s, int32_t mode) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    static const int bayer4[4][4] = {
        { 0,  8,  2, 10 },
        { 12, 4, 14,  6 },
        { 3, 11,  1,  9 },
        { 15, 7, 13,  5 }
    };
    static const uint32_t palette[4] = {
        0xFF0E1117,
        0xFF3A1628,
        0xFFB91C3C,
        0xFFFDE68A
    };

    const int rw = 160, rh = 90;
    cairo_surface_t* fb = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, rw, rh);
    uint8_t* data = cairo_image_surface_get_data(fb);
    int stride = cairo_image_surface_get_stride(fb);

    for (int y = 0; y < rh; y++) {
        uint32_t* row = (uint32_t*)(data + y * stride);
        for (int x = 0; x < rw; x++) {
            double u = (double)x / (double)rw;
            double v = (double)y / (double)rh;
            double val = 0.0;
            if (mode == 1) {
                double dx = u - 0.5, dy = v - 0.5;
                double dist = hypot(dx, dy) + 0.01;
                double ang = atan2(dy, dx);
                val = 0.5 + 0.5 * sin(6.0 / dist - time_s * 3.5 + cos(ang * 4.0));
            } else {
                val = 0.5 + 0.25 * sin(u * 9.0 + time_s * 2.2)
                          + 0.25 * cos(v * 7.0 - time_s * 1.7 + sin((u + v) * 6.0));
            }
            double scaled = val * 3.0;
            int idx = (int)scaled;
            double frac = scaled - (double)idx;
            double thresh = (double)(bayer4[y & 3][x & 3] + 0.5) / 16.0;
            if (frac > thresh && idx < 3) idx++;
            if (idx < 0) idx = 0;
            if (idx > 3) idx = 3;
            row[x] = palette[idx];
        }
    }
    cairo_surface_mark_dirty(fb);

    HemaSurface* s = &g_surfaces[handle];
    cairo_t* cr = s->cr;
    cairo_save(cr);
    cairo_scale(cr, (double)s->logical_w / (double)rw, (double)s->logical_h / (double)rh);
    cairo_set_source_surface(cr, fb, 0.0, 0.0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_paint(cr);
    cairo_restore(cr);
    cairo_surface_destroy(fb);
    return 0;
}

int32_t hema_surface_save_png(int32_t handle, const uint8_t* path, uint64_t path_len) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    char* cpath = (char*)malloc(path_len + 1);
    if (!cpath) return -2;
    memcpy(cpath, path, path_len);
    cpath[path_len] = '\0';
    cairo_status_t st = cairo_surface_write_to_png(g_surfaces[handle].surface, cpath);
    free(cpath);
    return st == CAIRO_STATUS_SUCCESS ? 0 : -3;
}

typedef struct {
    uint8_t* buf;
    uint64_t cap;
    uint64_t len;
    int overflow;
} MemPngWriter;

static cairo_status_t mem_png_write_cb(void* closure, const unsigned char* data, unsigned int length) {
    MemPngWriter* w = (MemPngWriter*)closure;
    if (w->len + (uint64_t)length > w->cap) {
        w->overflow = 1;
        return CAIRO_STATUS_WRITE_ERROR;
    }
    memcpy(w->buf + w->len, data, length);
    w->len += (uint64_t)length;
    return CAIRO_STATUS_SUCCESS;
}

int64_t hema_surface_encode_png_mem(int32_t handle, uint8_t* out_buf, uint64_t out_cap) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    MemPngWriter w = { out_buf, out_cap, 0, 0 };
    cairo_status_t st = cairo_surface_write_to_png_stream(g_surfaces[handle].surface, mem_png_write_cb, &w);
    if (st != CAIRO_STATUS_SUCCESS || w.overflow) return -2;
    return (int64_t)w.len;
}

/* Internal accessor used by hema_video_in.c */
int hema_internal_get_cairo_ctx(int32_t handle, cairo_t** out_cr) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    *out_cr = g_surfaces[handle].cr;
    return 0;
}

/* Fast 2-pass separable box blur on ARGB32 buffer for true Liquid Glass backdrop frost */
static void hema_box_blur_argb32(uint8_t* data, int w, int h, int stride, int radius) {
    if (radius < 1 || w < 2 || h < 2) return;
    if (radius > 40) radius = 40;
    uint8_t* tmp = (uint8_t*)malloc((size_t)h * (size_t)stride);
    if (!tmp) return;
    int diam = radius * 2 + 1;

    /* 2 passes approximates Gaussian blur smoothly */
    for (int pass = 0; pass < 2; pass++) {
        /* Horizontal pass -> tmp */
        for (int y = 0; y < h; y++) {
            uint8_t* src_row = data + y * stride;
            uint8_t* dst_row = tmp + y * stride;
            int sb = 0, sg = 0, sr = 0, sa = 0;
            for (int k = -radius; k <= radius; k++) {
                int cx = k < 0 ? 0 : (k >= w ? w - 1 : k);
                sb += src_row[cx * 4 + 0];
                sg += src_row[cx * 4 + 1];
                sr += src_row[cx * 4 + 2];
                sa += src_row[cx * 4 + 3];
            }
            for (int x = 0; x < w; x++) {
                dst_row[x * 4 + 0] = (uint8_t)(sb / diam);
                dst_row[x * 4 + 1] = (uint8_t)(sg / diam);
                dst_row[x * 4 + 2] = (uint8_t)(sr / diam);
                dst_row[x * 4 + 3] = (uint8_t)(sa / diam);
                int out_x = x - radius; if (out_x < 0) out_x = 0;
                int in_x = x + radius + 1; if (in_x >= w) in_x = w - 1;
                sb += src_row[in_x * 4 + 0] - src_row[out_x * 4 + 0];
                sg += src_row[in_x * 4 + 1] - src_row[out_x * 4 + 1];
                sr += src_row[in_x * 4 + 2] - src_row[out_x * 4 + 2];
                sa += src_row[in_x * 4 + 3] - src_row[out_x * 4 + 3];
            }
        }
        /* Vertical pass -> data */
        for (int x = 0; x < w; x++) {
            int sb = 0, sg = 0, sr = 0, sa = 0;
            for (int k = -radius; k <= radius; k++) {
                int cy = k < 0 ? 0 : (k >= h ? h - 1 : k);
                uint8_t* p = tmp + cy * stride + x * 4;
                sb += p[0]; sg += p[1]; sr += p[2]; sa += p[3];
            }
            for (int y = 0; y < h; y++) {
                uint8_t* d = data + y * stride + x * 4;
                d[0] = (uint8_t)(sb / diam);
                d[1] = (uint8_t)(sg / diam);
                d[2] = (uint8_t)(sr / diam);
                d[3] = (uint8_t)(sa / diam);
                int out_y = y - radius; if (out_y < 0) out_y = 0;
                int in_y = y + radius + 1; if (in_y >= h) in_y = h - 1;
                uint8_t* po = tmp + out_y * stride + x * 4;
                uint8_t* pi = tmp + in_y * stride + x * 4;
                sb += pi[0] - po[0];
                sg += pi[1] - po[1];
                sr += pi[2] - po[2];
                sa += pi[3] - po[3];
            }
        }
    }
    free(tmp);
}

/* Animated 4-orb studio aurora / mesh gradient backdrop for Liquid Glass scenes */
int32_t hema_draw_mesh_gradient(
    int32_t handle, double t_s,
    double bg_r, double bg_g, double bg_b,
    double c1_r, double c1_g, double c1_b,
    double c2_r, double c2_g, double c2_b,
    double c3_r, double c3_g, double c3_b
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    HemaSurface* s = &g_surfaces[handle];
    cairo_t* cr = s->cr;
    double w = (double)s->logical_w;
    double h = (double)s->logical_h;

    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, bg_r, bg_g, bg_b, 1.0);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    double ox1 = w * (0.24 + 0.12 * sin(t_s * 0.72));
    double oy1 = h * (0.28 + 0.14 * cos(t_s * 0.58));
    double ox2 = w * (0.76 + 0.11 * cos(t_s * 0.64 + 1.2));
    double oy2 = h * (0.34 + 0.13 * sin(t_s * 0.52 + 0.8));
    double ox3 = w * (0.50 + 0.16 * sin(t_s * 0.45 + 2.4));
    double oy3 = h * (0.78 + 0.10 * cos(t_s * 0.68 + 1.9));

    double rad = (w > h ? w : h) * 0.58;
    double orbs[3][6] = {
        { ox1, oy1, rad, c1_r, c1_g, c1_b },
        { ox2, oy2, rad * 0.92, c2_r, c2_g, c2_b },
        { ox3, oy3, rad * 0.85, c3_r, c3_g, c3_b }
    };
    for (int i = 0; i < 3; i++) {
        cairo_pattern_t* pat = cairo_pattern_create_radial(orbs[i][0], orbs[i][1], 10.0, orbs[i][0], orbs[i][1], orbs[i][2]);
        cairo_pattern_add_color_stop_rgba(pat, 0.0, orbs[i][3], orbs[i][4], orbs[i][5], 0.58);
        cairo_pattern_add_color_stop_rgba(pat, 0.55, orbs[i][3], orbs[i][4], orbs[i][5], 0.18);
        cairo_pattern_add_color_stop_rgba(pat, 1.0, orbs[i][3], orbs[i][4], orbs[i][5], 0.0);
        cairo_set_source(cr, pat);
        cairo_paint(cr);
        cairo_pattern_destroy(pat);
    }
    cairo_restore(cr);
    return 0;
}

/* True frosted Liquid Glass panel: live backdrop blur + tint + specular sheen + luminous rim + shadow */
int32_t hema_draw_liquid_glass_panel(
    int32_t handle, double x, double y, double w, double h, double radius,
    int32_t blur_px, double tint_r, double tint_g, double tint_b, double tint_a,
    double border_a, double sheen_a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (w < 4.0 || h < 4.0) return 0;
    HemaSurface* s = &g_surfaces[handle];
    cairo_t* cr = s->cr;

    /* 1. Soft elevated drop shadow */
    cairo_save(cr);
    for (int k = 3; k >= 1; k--) {
        double pad = (double)k * 6.0;
        hema_rounded_rect_path(cr, x - pad * 0.3, y + pad * 0.7, w + pad * 0.6, h + pad * 0.6, radius + pad * 0.3);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.08 * (4.0 - (double)k) / 3.0);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    /* 2. Extract live canvas region, blur at 1/2 resolution for speed, and composite clipped */
    cairo_surface_flush(s->surface);
    int ss = s->supersample;
    int ix = (int)floor(x * ss);
    int iy = (int)floor(y * ss);
    int iw = (int)ceil(w * ss);
    int ih = (int)ceil(h * ss);
    if (ix < 0) { iw += ix; ix = 0; }
    if (iy < 0) { ih += iy; iy = 0; }
    if (ix + iw > s->pixel_w) iw = s->pixel_w - ix;
    if (iy + ih > s->pixel_h) ih = s->pixel_h - iy;

    if (iw >= 8 && ih >= 8 && blur_px > 0) {
        int bw = iw / 2; if (bw < 4) bw = 4;
        int bh = ih / 2; if (bh < 4) bh = 4;
        cairo_surface_t* frost = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, bw, bh);
        cairo_t* fcr = cairo_create(frost);
        cairo_scale(fcr, (double)bw / (double)iw, (double)bh / (double)ih);
        cairo_set_source_surface(fcr, s->surface, (double)(-ix), (double)(-iy));
        cairo_paint(fcr);
        cairo_destroy(fcr);

        cairo_surface_flush(frost);
        int br = blur_px / 2;
        if (br < 2) br = 2;
        hema_box_blur_argb32(
            cairo_image_surface_get_data(frost),
            bw, bh, cairo_image_surface_get_stride(frost), br
        );
        cairo_surface_mark_dirty(frost);

        cairo_save(cr);
        hema_rounded_rect_path(cr, x, y, w, h, radius);
        cairo_clip(cr);
        cairo_translate(cr, (double)ix / (double)ss, (double)iy / (double)ss);
        cairo_scale(cr, ((double)iw / (double)ss) / (double)bw, ((double)ih / (double)ss) / (double)bh);
        cairo_set_source_surface(cr, frost, 0.0, 0.0);
        cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
        cairo_paint(cr);
        cairo_restore(cr);
        cairo_surface_destroy(frost);
    }

    /* 3. Translucent glass tint + diagonal specular highlight sheen */
    cairo_save(cr);
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_set_source_rgba(cr, tint_r, tint_g, tint_b, tint_a);
    cairo_fill_preserve(cr);

    cairo_pattern_t* sheen = cairo_pattern_create_linear(x, y, x + w * 0.65, y + h);
    cairo_pattern_add_color_stop_rgba(sheen, 0.0, 1.0, 1.0, 1.0, sheen_a);
    cairo_pattern_add_color_stop_rgba(sheen, 0.38, 1.0, 1.0, 1.0, sheen_a * 0.18);
    cairo_pattern_add_color_stop_rgba(sheen, 1.0, 1.0, 1.0, 1.0, 0.0);
    cairo_set_source(cr, sheen);
    cairo_fill(cr);
    cairo_pattern_destroy(sheen);

    /* 4. Luminous chromatic glass rim (bright top-left specular edge -> soft bottom-right) */
    cairo_pattern_t* rim = cairo_pattern_create_linear(x, y, x + w, y + h);
    cairo_pattern_add_color_stop_rgba(rim, 0.0, 1.0, 1.0, 1.0, border_a);
    cairo_pattern_add_color_stop_rgba(rim, 0.45, 0.82, 0.90, 1.0, border_a * 0.45);
    cairo_pattern_add_color_stop_rgba(rim, 1.0, 1.0, 1.0, 1.0, border_a * 0.18);
    hema_rounded_rect_path(cr, x + 0.75, y + 0.75, w - 1.5, h - 1.5, radius);
    cairo_set_source(cr, rim);
    cairo_set_line_width(cr, 1.8);
    cairo_stroke(cr);
    cairo_pattern_destroy(rim);
    cairo_restore(cr);
    return 0;
}

/* Studio cutout hand with optional horizontal mirror for left-handed preset */
int32_t hema_draw_doodle_hand_png_ex(
    int32_t handle,
    int32_t sprite_id,
    double nib_x, double nib_y,
    double hotspot_x, double hotspot_y,
    double angle_rad, double lift_progress, double hand_scale,
    int32_t flip_x
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (sprite_id < 0 || sprite_id >= HEMA_MAX_SPRITES || !g_sprites[sprite_id].in_use) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    cairo_surface_t* spr = g_sprites[sprite_id].surface;
    double lift = lift_progress < 0.0 ? 0.0 : (lift_progress > 1.0 ? 1.0 : lift_progress);
    double sc = hand_scale * (1.0 + 0.045 * lift);
    double sx = flip_x ? -sc : sc;
    double shadow_dx = (flip_x ? -12.0 : 12.0) + (flip_x ? -18.0 : 18.0) * lift;
    double shadow_dy = 16.0 + 22.0 * lift;
    double shadow_alpha = 0.20 - 0.08 * lift;

    cairo_save(cr);
    cairo_translate(cr, nib_x + shadow_dx, nib_y + shadow_dy);
    cairo_rotate(cr, flip_x ? -angle_rad : angle_rad);
    cairo_scale(cr, sx, sc);
    cairo_set_source_rgba(cr, 0.04, 0.06, 0.12, shadow_alpha);
    cairo_mask_surface(cr, spr, -hotspot_x, -hotspot_y);
    cairo_restore(cr);

    cairo_save(cr);
    cairo_translate(cr, nib_x, nib_y);
    cairo_rotate(cr, flip_x ? -angle_rad : angle_rad);
    cairo_scale(cr, sx, sc);
    cairo_set_source_surface(cr, spr, -hotspot_x, -hotspot_y);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
    cairo_paint(cr);
    cairo_restore(cr);
    return 0;
}

/* Hema v1.0.2: Circular arc stroke with round caps (Truchet tiles, Swiss dials) */
int32_t hema_draw_arc(
    int32_t handle,
    double cx, double cy, double radius,
    double a0, double a1, double line_w,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_set_line_width(cr, line_w);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy, radius, a0, a1);
    cairo_stroke(cr);
    cairo_restore(cr);
    return 0;
}

static double hema_poly_radius(double theta, int sides) {
    double sector = (2.0 * M_PI) / (double)sides;
    double half = sector * 0.5;
    double a = fmod(theta + M_PI * 10.0, sector) - half;
    double c = cos(a);
    if (c < 0.25) c = 0.25;
    return cos(half) / c;
}

static double hema_star_radius(double theta) {
    double sector = (2.0 * M_PI) / 5.0;
    double a = fmod(theta + M_PI * 10.0, sector) / sector; /* 0..1 */
    double d = fabs(a - 0.5) * 2.0; /* 1 at outer tip, 0 at inner valley */
    return 0.44 + 0.72 * pow(d, 1.35);
}

static double hema_morph_r(double theta, double shape_t) {
    /* 0=circle, 1=triangle, 2=5-point star, 3=organic square */
    double r0 = 1.0;
    double r1 = hema_poly_radius(theta, 3) * 1.18;
    double r2 = hema_star_radius(theta) * 1.05;
    double r3 = hema_poly_radius(theta + M_PI * 0.25, 4) * 1.02 + 0.055 * sin(theta * 4.0);
    if (shape_t <= 0.0) return r0;
    if (shape_t < 1.0) return r0 + (r1 - r0) * shape_t;
    if (shape_t < 2.0) return r1 + (r2 - r1) * (shape_t - 1.0);
    if (shape_t < 3.0) return r2 + (r3 - r2) * (shape_t - 2.0);
    return r3;
}

/* Hema v1.0.2: Continuous 120-vertex polar-morphing polygon (fill if stroke_w<=0, else wireframe) */
int32_t hema_draw_morph_shape(
    int32_t handle,
    double cx, double cy, double radius,
    double shape_t, double rot,
    double r, double g, double b, double a,
    double stroke_w
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    const int N = 120;
    for (int i = 0; i < N; i++) {
        double th = (2.0 * M_PI * (double)i) / (double)N;
        double rad = radius * hema_morph_r(th, shape_t);
        double px = cx + cos(th + rot) * rad;
        double py = cy + sin(th + rot) * rad;
        if (i == 0) cairo_move_to(cr, px, py);
        else cairo_line_to(cr, px, py);
    }
    cairo_close_path(cr);
    if (stroke_w <= 0.0) {
        cairo_fill(cr);
    } else {
        cairo_set_line_width(cr, stroke_w);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
    return 0;
}

/* Hema v1.0.2: Centered vector text with independent X/Y scale (variable-width & directional motion blur) */
int32_t hema_draw_text_scaled(
    int32_t handle,
    const uint8_t* text, uint64_t text_len,
    const uint8_t* font_desc, uint64_t font_len,
    double cx, double cy, double sx, double sy,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!text || text_len == 0) return 0;
    char* font_str = hema_resolve_font_desc(font_desc, font_len);
    if (!font_str) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* layout = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, layout);
    PangoFontDescription* desc = pango_font_description_from_string(font_str);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, (const char*)text, (int)text_len);

    PangoRectangle ink, logical;
    pango_layout_get_extents(layout, &ink, &logical);
    double lcx = ((double)logical.x + (double)logical.width * 0.5) / (double)PANGO_SCALE;
    double lcy = ((double)logical.y + (double)logical.height * 0.5) / (double)PANGO_SCALE;

    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_scale(cr, sx, sy);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, -lcx, -lcy);
    pango_cairo_layout_path(cr, layout);
    cairo_fill(cr);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(layout);
    free(font_str);
    return 0;
}

/* Hema v1.0.3: Filled 4-vertex polygon (3D isometric cube faces, area-chart bands, perspective ribbons) */
int32_t hema_fill_quad(
    int32_t handle,
    double x1, double y1, double x2, double y2,
    double x3, double y3, double x4, double y4,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_line_to(cr, x3, y3);
    cairo_line_to(cr, x4, y4);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_restore(cr);
    return 0;
}


/* Hema v1.0.5: Universal raster image loader (PNG, JPEG, WebP, BMP, TIFF via gdk-pixbuf -> premultiplied ARGB32) */
int32_t hema_load_image(const uint8_t* path, uint64_t path_len) {
    if (!path || path_len == 0 || path_len >= 511) return -1;
    char cpath[512];
    memcpy(cpath, path, path_len);
    cpath[path_len] = '\0';

    for (int32_t i = 0; i < HEMA_MAX_SPRITES; i++) {
        if (g_sprites[i].in_use && strcmp(g_sprites[i].path, cpath) == 0) {
            return i;
        }
    }

    int32_t slot = -1;
    for (int32_t i = 0; i < HEMA_MAX_SPRITES; i++) {
        if (!g_sprites[i].in_use) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return -2;

    GError* err = NULL;
    GdkPixbuf* pb = gdk_pixbuf_new_from_file(cpath, &err);
    if (!pb) {
        if (err) g_error_free(err);
        return -3;
    }

    int w = gdk_pixbuf_get_width(pb);
    int h = gdk_pixbuf_get_height(pb);
    int n_ch = gdk_pixbuf_get_n_channels(pb);
    int rowstride = gdk_pixbuf_get_rowstride(pb);
    const guchar* pixels = gdk_pixbuf_get_pixels(pb);

    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (cairo_surface_status(surf) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(surf);
        g_object_unref(pb);
        return -4;
    }

    unsigned char* dst_data = cairo_image_surface_get_data(surf);
    int dst_stride = cairo_image_surface_get_stride(surf);

    for (int y = 0; y < h; y++) {
        const guchar* src = pixels + y * rowstride;
        uint32_t* dst = (uint32_t*)(dst_data + y * dst_stride);
        for (int x = 0; x < w; x++) {
            uint32_t r = src[x * n_ch + 0];
            uint32_t g = src[x * n_ch + 1];
            uint32_t b = src[x * n_ch + 2];
            uint32_t a = (n_ch >= 4) ? src[x * n_ch + 3] : 255;
            if (a < 255) {
                r = (r * a + 127) / 255;
                g = (g * a + 127) / 255;
                b = (b * a + 127) / 255;
            }
            dst[x] = (a << 24) | (r << 16) | (g << 8) | b;
        }
    }
    cairo_surface_mark_dirty(surf);
    g_object_unref(pb);

    g_sprites[slot].in_use = 1;
    strcpy(g_sprites[slot].path, cpath);
    g_sprites[slot].w = w;
    g_sprites[slot].h = h;
    g_sprites[slot].surface = surf;
    return slot;
}

static void hema_set_blend_mode(cairo_t* cr, int32_t blend_mode) {
    if (blend_mode == 1) cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
    else if (blend_mode == 2) cairo_set_operator(cr, CAIRO_OPERATOR_SCREEN);
    else if (blend_mode == 3) cairo_set_operator(cr, CAIRO_OPERATOR_OVERLAY);
    else if (blend_mode == 4) cairo_set_operator(cr, CAIRO_OPERATOR_DARKEN);
    else cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
}

static void hema_rounded_clip(cairo_t* cr, double x, double y, double w, double h, double r) {
    if (r <= 0.0) return;
    double mr = (w < h ? w : h) * 0.5;
    if (r > mr) r = mr;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI * 0.5, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, M_PI * 0.5);
    cairo_arc(cr, x + r, y + h - r, r, M_PI * 0.5, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, M_PI * 1.5);
    cairo_close_path(cr);
    cairo_clip(cr);
}

/* Hema v1.0.5: General-purpose raster image/cutout compositor with transform, aspect-fit, clip, alpha, and blend mode */
int32_t hema_draw_image_ex(
    int32_t handle, int32_t sprite_id,
    double cx, double cy, double target_w, double target_h,
    double angle_rad, double alpha, double corner_radius, int32_t blend_mode
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (sprite_id < 0 || sprite_id >= HEMA_MAX_SPRITES || !g_sprites[sprite_id].in_use) return -2;
    if (alpha <= 0.001) return 0;

    HemaSprite* sp = &g_sprites[sprite_id];
    double sw = (double)sp->w;
    double sh = (double)sp->h;
    if (sw <= 0.0 || sh <= 0.0) return -3;

    double dw = target_w;
    double dh = target_h;
    if (dw <= 0.0 && dh <= 0.0) { dw = sw; dh = sh; }
    else if (dh <= 0.0) { dh = dw * (sh / sw); }
    else if (dw <= 0.0) { dw = dh * (sw / sh); }

    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    if (fabs(angle_rad) > 1e-6) cairo_rotate(cr, angle_rad);
    if (corner_radius > 0.0) {
        hema_rounded_clip(cr, -dw * 0.5, -dh * 0.5, dw, dh, corner_radius);
    }
    cairo_scale(cr, dw / sw, dh / sh);
    cairo_set_source_surface(cr, sp->surface, -sw * 0.5, -sh * 0.5);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
    hema_set_blend_mode(cr, blend_mode);
    if (alpha >= 0.999) cairo_paint(cr);
    else cairo_paint_with_alpha(cr, alpha);
    cairo_restore(cr);
    return 0;
}

/* Hema v1.0.5: Zoetrope / phenakistoscope radial ring of raster sprites */
int32_t hema_draw_image_radial_ring(
    int32_t handle, int32_t sprite_id,
    double cx, double cy, double ring_radius, int32_t count,
    double item_size, double rot_offset, double alpha, int32_t blend_mode
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (sprite_id < 0 || sprite_id >= HEMA_MAX_SPRITES || !g_sprites[sprite_id].in_use) return -2;
    if (count <= 0 || alpha <= 0.001) return 0;

    for (int32_t i = 0; i < count; i++) {
        double theta = rot_offset + (2.0 * M_PI * (double)i) / (double)count;
        double ix = cx + cos(theta) * ring_radius;
        double iy = cy + sin(theta) * ring_radius;
        double tangent_ang = theta + M_PI * 0.5;
        hema_draw_image_ex(handle, sprite_id, ix, iy, item_size, 0.0, tangent_ang, alpha, 0.0, blend_mode);
    }
    return 0;
}

/* Hema v1.0.5: Organic tapered starburst / asterisk emblem with staggered ray reveal */
int32_t hema_draw_starburst(
    int32_t handle, double cx, double cy,
    double outer_r, double inner_r, int32_t rays,
    double rot_rad, double spread_progress,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (rays < 3 || outer_r <= 0.5 || a <= 0.001) return 0;

    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_rotate(cr, rot_rad);
    cairo_set_source_rgba(cr, r, g, b, a);

    /* Center hub */
    double hub_r = inner_r * (spread_progress < 1.0 ? spread_progress : 1.0);
    if (hub_r > 0.5) {
        cairo_arc(cr, 0.0, 0.0, hub_r, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    for (int32_t i = 0; i < rays; i++) {
        double ray_t = spread_progress * (double)rays - (double)i * 0.45;
        if (ray_t <= 0.0) continue;
        if (ray_t > 1.0) ray_t = 1.0;
        double ang = (2.0 * M_PI * (double)i) / (double)rays;
        /* Subtle organic length & thickness variation per ray */
        double len_var = 0.86 + 0.14 * sin((double)i * 2.31 + 0.7);
        double rad = outer_r * len_var * ray_t;
        double base_w = inner_r * 0.42;
        double tip_w = outer_r * (0.085 + 0.025 * cos((double)i * 1.7));

        cairo_save(cr);
        cairo_rotate(cr, ang);
        cairo_move_to(cr, 0.0, -base_w);
        cairo_line_to(cr, rad, -tip_w);
        cairo_arc(cr, rad, 0.0, tip_w, -M_PI * 0.5, M_PI * 0.5);
        cairo_line_to(cr, 0.0, base_w);
        cairo_close_path(cr);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    cairo_restore(cr);
    return 0;
}

/* ==================== v1.1.1 STUDIO GRADIENTS & OPTICAL BLOOM ==================== */

int32_t hema_fill_rect_grad(
    int32_t handle,
    double x, double y, double w, double h, double radius,
    double x0, double y0, double r0, double g0, double b0, double a0,
    double x1, double y1, double r1, double g1, double b1, double a1
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    hema_rounded_rect_path(cr, x, y, w, h, radius);
    cairo_pattern_t* pat = cairo_pattern_create_linear(x0, y0, x1, y1);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, r0, g0, b0, a0);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r1, g1, b1, a1);
    cairo_set_source(cr, pat);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);
    cairo_restore(cr);
    return 0;
}

int32_t hema_fill_optical_glow(
    int32_t handle,
    double cx, double cy, double r_inner, double r_outer,
    double r, double g, double b, double a_inner, double a_outer
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (r_outer <= 0.5) return 0;
    cairo_t* cr = g_surfaces[handle].cr;
    cairo_save(cr);
    cairo_pattern_t* pat = cairo_pattern_create_radial(cx, cy, r_inner, cx, cy, r_outer);
    cairo_pattern_add_color_stop_rgba(pat, 0.00, r, g, b, a_inner);
    cairo_pattern_add_color_stop_rgba(pat, 0.25, r, g, b, a_inner * 0.62 + a_outer * 0.38);
    cairo_pattern_add_color_stop_rgba(pat, 0.55, r, g, b, a_inner * 0.22 + a_outer * 0.78);
    cairo_pattern_add_color_stop_rgba(pat, 0.82, r, g, b, a_inner * 0.05 + a_outer * 0.95);
    cairo_pattern_add_color_stop_rgba(pat, 1.00, r, g, b, a_outer);
    cairo_set_source(cr, pat);
    cairo_arc(cr, cx, cy, r_outer, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);
    cairo_restore(cr);
    return 0;
}

static void box_blur_argb32(uint8_t* data, int w, int h, int stride, int radius) {
    if (radius < 1 || w <= 2 || h <= 2) return;
    uint8_t* tmp = (uint8_t*)malloc((size_t)stride * (size_t)h);
    if (!tmp) return;
    int div = radius * 2 + 1;

    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < h; y++) {
            uint8_t* src = data + (size_t)y * (size_t)stride;
            uint8_t* dst = tmp + (size_t)y * (size_t)stride;
            int sum[4] = {0, 0, 0, 0};
            for (int k = -radius; k <= radius; k++) {
                int x = k < 0 ? 0 : (k >= w ? w - 1 : k);
                for (int c = 0; c < 4; c++) sum[c] += src[x * 4 + c];
            }
            for (int x = 0; x < w; x++) {
                for (int c = 0; c < 4; c++) dst[x * 4 + c] = (uint8_t)(sum[c] / div);
                int x_rem = x - radius; if (x_rem < 0) x_rem = 0;
                int x_add = x + radius + 1; if (x_add >= w) x_add = w - 1;
                for (int c = 0; c < 4; c++) sum[c] += src[x_add * 4 + c] - src[x_rem * 4 + c];
            }
        }
        for (int x = 0; x < w; x++) {
            int sum[4] = {0, 0, 0, 0};
            for (int k = -radius; k <= radius; k++) {
                int y = k < 0 ? 0 : (k >= h ? h - 1 : k);
                uint8_t* p = tmp + (size_t)y * (size_t)stride + x * 4;
                for (int c = 0; c < 4; c++) sum[c] += p[c];
            }
            for (int y = 0; y < h; y++) {
                uint8_t* d = data + (size_t)y * (size_t)stride + x * 4;
                for (int c = 0; c < 4; c++) d[c] = (uint8_t)(sum[c] / div);
                int y_rem = y - radius; if (y_rem < 0) y_rem = 0;
                int y_add = y + radius + 1; if (y_add >= h) y_add = h - 1;
                uint8_t* pr = tmp + (size_t)y_rem * (size_t)stride + x * 4;
                uint8_t* pa = tmp + (size_t)y_add * (size_t)stride + x * 4;
                for (int c = 0; c < 4; c++) sum[c] += pa[c] - pr[c];
            }
        }
    }
    free(tmp);
}

int32_t hema_draw_text_glow(
    int32_t handle,
    const uint8_t* text_ptr, uint64_t text_len,
    const uint8_t* font_ptr, uint64_t font_len,
    double cx, double cy, double sx, double sy,
    double r, double g, double b, double a,
    double glow_radius, double glow_alpha
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    if (!text_ptr || text_len == 0) return 0;

    char* fbuf = hema_resolve_font_desc(font_ptr, font_len);
    if (!fbuf) return -2;

    cairo_t* cr = g_surfaces[handle].cr;
    PangoLayout* lay = pango_cairo_create_layout(cr);
    hema_apply_smooth_font_options(cr, lay);
    PangoFontDescription* desc = pango_font_description_from_string(fbuf);
    pango_layout_set_font_description(lay, desc);
    pango_layout_set_text(lay, (const char*)text_ptr, (int)text_len);

    PangoRectangle ink, logical;
    pango_layout_get_extents(lay, &ink, &logical);
    double lw_d = (double)logical.width / (double)PANGO_SCALE;
    double lh_d = (double)logical.height / (double)PANGO_SCALE;
    double lcx = ((double)logical.x + (double)logical.width * 0.5) / (double)PANGO_SCALE;
    double lcy = ((double)logical.y + (double)logical.height * 0.5) / (double)PANGO_SCALE;

    /* 1. True 2-pass Gaussian-like optical bloom rendered via vector paths on its own PangoContext */
    if (glow_radius >= 2.0 && glow_alpha > 0.01 && lw_d > 1.0 && lh_d > 1.0) {
        int pad = (int)(glow_radius * 2.8) + 24;
        int bw = (int)(lw_d * fabs(sx)) + pad * 2;
        int bh = (int)(lh_d * fabs(sy)) + pad * 2;
        if (bw > 2200) bw = 2200;
        if (bh > 1200) bh = 1200;

        cairo_surface_t* glow_s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, bw, bh);
        cairo_t* gcr = cairo_create(glow_s);
        PangoLayout* glay = pango_cairo_create_layout(gcr);
        hema_apply_smooth_font_options(gcr, glay);
        pango_layout_set_font_description(glay, desc);
        pango_layout_set_text(glay, (const char*)text_ptr, (int)text_len);

        cairo_translate(gcr, bw * 0.5, bh * 0.5);
        cairo_scale(gcr, sx, sy);
        cairo_set_source_rgba(gcr, r, g, b, glow_alpha);
        cairo_move_to(gcr, -lcx, -lcy);
        pango_cairo_layout_path(gcr, glay);
        cairo_fill(gcr);
        cairo_surface_flush(glow_s);

        box_blur_argb32(
            cairo_image_surface_get_data(glow_s),
            bw, bh, cairo_image_surface_get_stride(glow_s),
            (int)glow_radius
        );
        cairo_surface_mark_dirty(glow_s);

        cairo_save(cr);
        cairo_set_source_surface(cr, glow_s, cx - bw * 0.5, cy - bh * 0.5);
        cairo_paint(cr);
        cairo_restore(cr);

        g_object_unref(glay);
        cairo_destroy(gcr);
        cairo_surface_destroy(glow_s);
    }

    /* 2. Razor-sharp vector foreground text on top */
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_scale(cr, sx, sy);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, -lcx, -lcy);
    pango_cairo_layout_path(cr, lay);
    cairo_fill(cr);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(lay);
    free(fbuf);
    return 0;
}

int32_t hema_camera_begin(int32_t handle, double cam_x, double cam_y, double zoom) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    HemaSurface* s = &g_surfaces[handle];
    if (!s || !s->cr) return -1;
    if (zoom < 0.05) zoom = 0.05;
    cairo_save(s->cr);
    cairo_translate(s->cr, (double)s->logical_w * 0.5, (double)s->logical_h * 0.5);
    cairo_scale(s->cr, zoom, zoom);
    cairo_translate(s->cr, -cam_x, -cam_y);
    return 0;
}

int32_t hema_camera_end(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    HemaSurface* s = &g_surfaces[handle];
    if (!s || !s->cr) return -1;
    cairo_restore(s->cr);
    return 0;
}

int32_t hema_draw_world_grid(
    int32_t handle,
    double cam_x, double cam_y, double zoom,
    double step, double line_w,
    double r, double g, double b, double a
) {
    if (handle < 0 || handle >= HEMA_MAX_SURFACES || !g_surfaces[handle].in_use) return -1;
    HemaSurface* s = &g_surfaces[handle];
    if (!s || !s->cr) return -1;
    if (zoom < 0.05) zoom = 0.05;
    if (step < 8.0) step = 8.0;
    double half_w = ((double)s->logical_w * 0.5) / zoom;
    double half_h = ((double)s->logical_h * 0.5) / zoom;
    double min_x = cam_x - half_w - step;
    double max_x = cam_x + half_w + step;
    double min_y = cam_y - half_h - step;
    double max_y = cam_y + half_h + step;
    double gx0 = floor(min_x / step) * step;
    double gy0 = floor(min_y / step) * step;

    cairo_save(s->cr);
    cairo_set_source_rgba(s->cr, r, g, b, a);
    cairo_set_line_width(s->cr, line_w / zoom);
    for (double x = gx0; x <= max_x; x += step) {
        cairo_move_to(s->cr, x, min_y);
        cairo_line_to(s->cr, x, max_y);
    }
    for (double y = gy0; y <= max_y; y += step) {
        cairo_move_to(s->cr, min_x, y);
        cairo_line_to(s->cr, max_x, y);
    }
    cairo_stroke(s->cr);
    cairo_restore(s->cr);
    return 0;
}

// =============================================================================
// HEMA v2.1.0 NATIVE C99 3D ENGINE (ZERO GPU/CHROMIUM/GPL DEPS, Z-SORTED TOON+SHADED)
// =============================================================================
typedef struct { double x, y, z; } H3Vec;

static H3Vec h3_rot(H3Vec p, double yaw, double pitch, double roll) {
    double cy = cos(yaw), sy = sin(yaw);
    double x1 = p.x * cy + p.z * sy;
    double z1 = -p.x * sy + p.z * cy;
    double cp = cos(pitch), sp = sin(pitch);
    double y2 = p.y * cp - z1 * sp;
    double z2 = p.y * sp + z1 * cp;
    double cr = cos(roll), sr = sin(roll);
    H3Vec out;
    out.x = x1 * cr - y2 * sr;
    out.y = x1 * sr + y2 * cr;
    out.z = z2;
    return out;
}

typedef struct {
    int type; // 0 = sphere, 1 = cylinder/bond, 2 = shaded tri
    double depth;
    double x0, y0, x1, y1, x2, y2;
    double rad;
    double r, g, b, a;
    double stroke_w;
} H3Prim;

static int h3_cmp_prim(const void *a, const void *b) {
    double da = ((const H3Prim *)a)->depth;
    double db = ((const H3Prim *)b)->depth;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

static void h3_proj(H3Vec p, double cx, double cy, double sc, double *ox, double *oy, double *pscale) {
    double fov = 4.4;
    double dz = fov - p.z;
    if (dz < 0.8) dz = 0.8;
    double k = (fov / dz) * sc;
    *ox = cx + p.x * k;
    *oy = cy - p.y * k;
    if (pscale) *pscale = fov / dz;
}

static void h3_flush_prims(cairo_t *cr, H3Prim *prims, int n) {
    qsort(prims, (size_t)n, sizeof(H3Prim), h3_cmp_prim);
    for (int i = 0; i < n; i++) {
        H3Prim *p = &prims[i];
        if (p->type == 0) {
            // Shaded 3D glossy sphere with crisp ink outline
            cairo_save(cr);
            cairo_pattern_t *pat = cairo_pattern_create_radial(
                p->x0 - p->rad * 0.32, p->y0 - p->rad * 0.32, p->rad * 0.08,
                p->x0, p->y0, p->rad * 1.05
            );
            double hi_r = p->r + (1.0 - p->r) * 0.65;
            double hi_g = p->g + (1.0 - p->g) * 0.65;
            double hi_b = p->b + (1.0 - p->b) * 0.65;
            cairo_pattern_add_color_stop_rgba(pat, 0.0, hi_r, hi_g, hi_b, p->a);
            cairo_pattern_add_color_stop_rgba(pat, 0.55, p->r, p->g, p->b, p->a);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, p->r * 0.42, p->g * 0.42, p->b * 0.42, p->a);
            cairo_arc(cr, p->x0, p->y0, p->rad, 0.0, 6.28318530718);
            cairo_set_source(cr, pat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(pat);
            cairo_set_source_rgba(cr, 0.06, 0.09, 0.16, 0.85 * p->a);
            cairo_set_line_width(cr, p->stroke_w);
            cairo_stroke(cr);
            cairo_restore(cr);
        } else if (p->type == 1) {
            // Shaded 3D cylindrical bond/rung
            cairo_save(cr);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_set_source_rgba(cr, 0.06, 0.09, 0.16, 0.80 * p->a);
            cairo_set_line_width(cr, p->rad + 3.2);
            cairo_move_to(cr, p->x0, p->y0);
            cairo_line_to(cr, p->x1, p->y1);
            cairo_stroke(cr);
            cairo_set_source_rgba(cr, p->r, p->g, p->b, p->a);
            cairo_set_line_width(cr, p->rad);
            cairo_move_to(cr, p->x0, p->y0);
            cairo_line_to(cr, p->x1, p->y1);
            cairo_stroke(cr);
            cairo_restore(cr);
        } else if (p->type == 2) {
            // Cel/Lambertian shaded 3D triangle with crisp ink edge
            cairo_save(cr);
            cairo_move_to(cr, p->x0, p->y0);
            cairo_line_to(cr, p->x1, p->y1);
            cairo_line_to(cr, p->x2, p->y2);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, p->r, p->g, p->b, p->a);
            cairo_fill_preserve(cr);
            if (p->stroke_w > 0.1) {
                cairo_set_source_rgba(cr, 0.06, 0.09, 0.16, 0.45 * p->a);
                cairo_set_line_width(cr, p->stroke_w);
                cairo_stroke(cr);
            } else {
                cairo_new_path(cr);
            }
            cairo_restore(cr);
        }
    }
}

int32_t hema_draw_mesh_3d(
    int32_t surf_handle,
    int32_t kind_id,
    double cx, double cy,
    double scale,
    double yaw, double pitch, double roll,
    double br, double bg, double bb, double alpha
) {
    if (alpha <= 0.001) return 0;
    cairo_t *cr = NULL;
    if (hema_internal_get_cairo_ctx(surf_handle, &cr) != 0 || !cr) return -1;

    H3Prim prims[1024];
    int np = 0;

    if (kind_id == 0) {
        // 0: Rotating 3D DNA Double Helix (20 base-pair rungs + 40 glossy phosphate backbone spheres)
        int pairs = 20;
        for (int i = 0; i < pairs && np < 980; i++) {
            double u = ((double)i / (double)(pairs - 1)) * 2.0 - 1.0; // -1..1
            double y = u * 1.45;
            double ang = u * 4.4;
            double r = 0.56;
            H3Vec a0 = { cos(ang) * r, y, sin(ang) * r };
            H3Vec b0 = { -cos(ang) * r, y, -sin(ang) * r };
            H3Vec a = h3_rot(a0, yaw, pitch, roll);
            H3Vec b = h3_rot(b0, yaw, pitch, roll);
            double ax, ay, ask, bx, by, bsk;
            h3_proj(a, cx, cy, scale, &ax, &ay, &ask);
            h3_proj(b, cx, cy, scale, &bx, &by, &bsk);

            // Base-pair rung (split into 2 colored halves!)
            double mx = (ax + bx) * 0.5, my = (ay + by) * 0.5;
            double mid_z = (a.z + b.z) * 0.5;
            double c1r = (i % 2 == 0) ? 0.94 : 0.06, c1g = (i % 2 == 0) ? 0.27 : 0.72, c1b = (i % 2 == 0) ? 0.27 : 0.51;
            double c2r = (i % 2 == 0) ? 0.96 : 0.15, c2g = (i % 2 == 0) ? 0.62 : 0.39, c2b = (i % 2 == 0) ? 0.04 : 0.92;
            prims[np++] = (H3Prim){ 1, mid_z - 0.02, ax, ay, mx, my, 0, 0, 7.0 * ask, c1r, c1g, c1b, alpha, 1.5 };
            prims[np++] = (H3Prim){ 1, mid_z - 0.01, mx, my, bx, by, 0, 0, 7.0 * bsk, c2r, c2g, c2b, alpha, 1.5 };

            // Backbone spheres
            prims[np++] = (H3Prim){ 0, a.z, ax, ay, 0, 0, 0, 0, 12.5 * ask, 0.14, 0.39, 0.92, alpha, 2.0 };
            prims[np++] = (H3Prim){ 0, b.z, bx, by, 0, 0, 0, 0, 12.5 * bsk, 0.96, 0.62, 0.04, alpha, 2.0 };
        }
    } else if (kind_id == 1) {
        // 1: 3D Organic Molecule (Hexagonal Carbon Ring + Oxygen/Nitrogen/Hydrogen Side Atoms + Bonds)
        H3Vec atoms[14];
        double ar[14], ag[14], ab[14], asz[14];
        int na = 0;
        for (int i = 0; i < 6; i++) {
            double ang = (double)i * 1.04719755;
            atoms[na] = (H3Vec){ cos(ang) * 0.78, sin(ang) * 0.78, (i % 2 == 0 ? 0.12 : -0.12) };
            ar[na] = 0.20; ag[na] = 0.25; ab[na] = 0.33; asz[na] = 22.0; na++;
        }
        // Attached functional groups (O, N, H)
        for (int i = 0; i < 6; i++) {
            double ang = (double)i * 1.04719755;
            atoms[na] = (H3Vec){ cos(ang) * 1.42, sin(ang) * 1.42, (i % 2 == 0 ? -0.25 : 0.25) };
            if (i == 0 || i == 3) { ar[na]=0.94; ag[na]=0.27; ab[na]=0.27; asz[na]=24.0; }
            else if (i == 1 || i == 4) { ar[na]=0.15; ag[na]=0.39; ab[na]=0.92; asz[na]=22.0; }
            else { ar[na]=0.06; ag[na]=0.72; ab[na]=0.51; asz[na]=18.0; }
            na++;
        }
        // Top & bottom axial atoms
        atoms[na] = (H3Vec){ 0.0, 0.0, 0.82 }; ar[na]=0.96; ag[na]=0.62; ab[na]=0.04; asz[na]=20.0; na++;
        atoms[na] = (H3Vec){ 0.0, 0.0, -0.82 }; ar[na]=0.96; ag[na]=0.62; ab[na]=0.04; asz[na]=20.0; na++;

        H3Vec rpts[14]; double sx[14], sy[14], sk[14];
        for (int i = 0; i < na; i++) {
            rpts[i] = h3_rot(atoms[i], yaw, pitch, roll);
            h3_proj(rpts[i], cx, cy, scale, &sx[i], &sy[i], &sk[i]);
            prims[np++] = (H3Prim){ 0, rpts[i].z, sx[i], sy[i], 0, 0, 0, 0, asz[i] * sk[i], ar[i], ag[i], ab[i], alpha, 2.2 };
        }
        // Ring bonds + radial bonds + axial bonds
        for (int i = 0; i < 6; i++) {
            int j = (i + 1) % 6;
            prims[np++] = (H3Prim){ 1, (rpts[i].z + rpts[j].z) * 0.5 - 0.05, sx[i], sy[i], sx[j], sy[j], 0, 0, 9.0 * sk[i], 0.58, 0.64, 0.72, alpha, 1.5 };
            prims[np++] = (H3Prim){ 1, (rpts[i].z + rpts[i+6].z) * 0.5 - 0.05, sx[i], sy[i], sx[i+6], sy[i+6], 0, 0, 7.5 * sk[i], 0.71, 0.75, 0.81, alpha, 1.5 };
        }
        prims[np++] = (H3Prim){ 1, (rpts[12].z + rpts[13].z) * 0.5 - 0.05, sx[12], sy[12], sx[13], sy[13], 0, 0, 6.5 * sk[12], 0.96, 0.75, 0.20, alpha, 1.5 };
    } else if (kind_id == 2) {
        // 2: 3D Shaded Planet + Tilted Ring + Orbiting 3D Moon!
        int segs = 36;
        // Back half of ring (z < 0) + Front half (z >= 0) depth-sorted with planet sphere & moon!
        H3Vec p0 = { 0, 0, 0 };
        double px, py, psk;
        h3_proj(p0, cx, cy, scale, &px, &py, &psk);
        prims[np++] = (H3Prim){ 0, 0.0, px, py, 0, 0, 0, 0, 0.78 * scale, br, bg, bb, alpha, 3.0 };

        for (int i = 0; i < segs && np < 960; i++) {
            double a0 = ((double)i / (double)segs) * 6.28318530718;
            double a1 = ((double)(i + 1) / (double)segs) * 6.28318530718;
            H3Vec r0 = h3_rot((H3Vec){ cos(a0) * 1.42, 0.0, sin(a0) * 1.42 }, yaw * 0.5, pitch + 0.42, roll + 0.25);
            H3Vec r1 = h3_rot((H3Vec){ cos(a1) * 1.42, 0.0, sin(a1) * 1.42 }, yaw * 0.5, pitch + 0.42, roll + 0.25);
            double x0, y0, s0, x1, y1, s1;
            h3_proj(r0, cx, cy, scale, &x0, &y0, &s0);
            h3_proj(r1, cx, cy, scale, &x1, &y1, &s1);
            prims[np++] = (H3Prim){ 1, (r0.z + r1.z) * 0.5, x0, y0, x1, y1, 0, 0, 12.0 * s0, 0.96, 0.72, 0.16, 0.92 * alpha, 1.5 };
        }
        // Orbiting 3D Moon
        H3Vec moon = h3_rot((H3Vec){ cos(yaw * 1.6) * 1.75, sin(yaw * 1.6) * 0.35, sin(yaw * 1.6) * 1.75 }, 0.0, pitch + 0.25, roll);
        double mx, my, msk;
        h3_proj(moon, cx, cy, scale, &mx, &my, &msk);
        prims[np++] = (H3Prim){ 0, moon.z, mx, my, 0, 0, 0, 0, 22.0 * msk, 0.82, 0.85, 0.90, alpha, 2.2 };
    } else {
        // 3: 3D Shaded Torus (18 x 10 quads = 360 cel-shaded triangles with ink edges!)
        int nu = 18, nv = 10;
        double R = 0.95, r = 0.38;
        H3Vec light = { -0.5, 0.7, 0.8 };
        double ll = sqrt(light.x*light.x + light.y*light.y + light.z*light.z);
        light.x /= ll; light.y /= ll; light.z /= ll;
        for (int iu = 0; iu < nu && np < 980; iu++) {
            double u0 = ((double)iu / (double)nu) * 6.28318530718;
            double u1 = ((double)(iu + 1) / (double)nu) * 6.28318530718;
            for (int iv = 0; iv < nv && np < 980; iv++) {
                double v0 = ((double)iv / (double)nv) * 6.28318530718;
                double v1 = ((double)(iv + 1) / (double)nv) * 6.28318530718;
                H3Vec p00 = h3_rot((H3Vec){ (R + r*cos(v0))*cos(u0), (R + r*cos(v0))*sin(u0), r*sin(v0) }, yaw, pitch, roll);
                H3Vec p10 = h3_rot((H3Vec){ (R + r*cos(v0))*cos(u1), (R + r*cos(v0))*sin(u1), r*sin(v0) }, yaw, pitch, roll);
                H3Vec p11 = h3_rot((H3Vec){ (R + r*cos(v1))*cos(u1), (R + r*cos(v1))*sin(u1), r*sin(v1) }, yaw, pitch, roll);
                H3Vec p01 = h3_rot((H3Vec){ (R + r*cos(v1))*cos(u0), (R + r*cos(v1))*sin(u0), r*sin(v1) }, yaw, pitch, roll);
                H3Vec e1 = { p10.x - p00.x, p10.y - p00.y, p10.z - p00.z };
                H3Vec e2 = { p01.x - p00.x, p01.y - p00.y, p01.z - p00.z };
                H3Vec n = { e1.y*e2.z - e1.z*e2.y, e1.z*e2.x - e1.x*e2.z, e1.x*e2.y - e1.y*e2.x };
                double nl = sqrt(n.x*n.x + n.y*n.y + n.z*n.z);
                if (nl < 1e-6) continue;
                n.x /= nl; n.y /= nl; n.z /= nl;
                if (n.z < -0.05) continue; // Back-face culling
                double ndl = n.x*light.x + n.y*light.y + n.z*light.z;
                if (ndl < 0.0) ndl = 0.0;
                double shade = 0.35 + 0.65 * ndl;
                double x00,y00,x10,y10,x11,y11,x01,y01;
                h3_proj(p00, cx, cy, scale, &x00, &y00, NULL);
                h3_proj(p10, cx, cy, scale, &x10, &y10, NULL);
                h3_proj(p11, cx, cy, scale, &x11, &y11, NULL);
                h3_proj(p01, cx, cy, scale, &x01, &y01, NULL);
                double zavg = (p00.z + p10.z + p11.z + p01.z) * 0.25;
                prims[np++] = (H3Prim){ 2, zavg, x00, y00, x10, y10, x11, y11, 0, br*shade, bg*shade, bb*shade, alpha, 1.0 };
                prims[np++] = (H3Prim){ 2, zavg, x00, y00, x11, y11, x01, y01, 0, br*shade, bg*shade, bb*shade, alpha, 1.0 };
            }
        }
    }

    h3_flush_prims(cr, prims, np);
    return 0;
}

#include "hema_characters.c"
#include "hema_broadcast.c"
