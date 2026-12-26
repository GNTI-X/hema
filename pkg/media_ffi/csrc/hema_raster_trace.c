// Hema v0.5.0: Native Raster Image -> Canny Contour Tracer & Diagonal Color-Reveal Compositor
// Loads PNG, JPG, WebP, BMP via gdk-pixbuf-2.0, extracts clean 1-px Canny edges,
// chains 8-connected contours, simplifies via Ramer-Douglas-Peucker, and orders
// strokes with nearest-neighbor chaining for natural studio-hand illustration flow.

#include <cairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Defined in hema_canvas.c
extern int hema_internal_get_cairo_ctx(int32_t handle, cairo_t **out_cr);

typedef struct {
    double *xy;      // interleaved [x0, y0, x1, y1, ...] in stage coordinates
    int32_t n_pts;
    double arc_len;
} TracedStroke;

typedef struct {
    int in_use;
    cairo_surface_t *color_surf; // ARGB32 with white-to-alpha feather for seamless whiteboard blend
    int img_w;
    int img_h;
    double fit_x;
    double fit_y;
    double fit_w;
    double fit_h;
    TracedStroke *strokes;
    int32_t n_strokes;
} RasterDoodleSlot;

#define MAX_RASTER_SLOTS 64
static RasterDoodleSlot g_rasters[MAX_RASTER_SLOTS];

static double pt_line_dist(double px, double py, double x1, double y1, double x2, double y2) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double len2 = dx * dx + dy * dy;
    if (len2 < 1e-9) return hypot(px - x1, py - y1);
    double t = ((px - x1) * dx + (py - y1) * dy) / len2;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return hypot(px - (x1 + t * dx), py - (y1 + t * dy));
}

static void rdp_recurse(const double *in_xy, int s, int e, double eps, uint8_t *keep) {
    if (e <= s + 1) return;
    double max_d = -1.0;
    int idx = s;
    double x1 = in_xy[s * 2], y1 = in_xy[s * 2 + 1];
    double x2 = in_xy[e * 2], y2 = in_xy[e * 2 + 1];
    for (int i = s + 1; i < e; i++) {
        double d = pt_line_dist(in_xy[i * 2], in_xy[i * 2 + 1], x1, y1, x2, y2);
        if (d > max_d) {
            max_d = d;
            idx = i;
        }
    }
    if (max_d > eps) {
        keep[idx] = 1;
        rdp_recurse(in_xy, s, idx, eps, keep);
        rdp_recurse(in_xy, idx, e, eps, keep);
    }
}

static int cmp_stroke_len_desc(const void *a, const void *b) {
    const TracedStroke *sa = (const TracedStroke *)a;
    const TracedStroke *sb = (const TracedStroke *)b;
    if (sb->arc_len > sa->arc_len) return 1;
    if (sb->arc_len < sa->arc_len) return -1;
    return 0;
}

static void free_raster_slot(RasterDoodleSlot *slot) {
    if (slot->color_surf) {
        cairo_surface_destroy(slot->color_surf);
        slot->color_surf = NULL;
    }
    if (slot->strokes) {
        for (int32_t i = 0; i < slot->n_strokes; i++) {
            free(slot->strokes[i].xy);
        }
        free(slot->strokes);
        slot->strokes = NULL;
    }
    slot->n_strokes = 0;
    slot->in_use = 0;
}

int32_t hema_raster_open(
    const uint8_t *path_ptr, uint64_t path_len,
    double dst_x, double dst_y, double dst_w, double dst_h,
    int32_t max_strokes
) {
    if (!path_ptr || path_len == 0 || path_len >= 1023 || dst_w <= 0.0 || dst_h <= 0.0) return -1;
    char path[1024];
    memcpy(path, path_ptr, (size_t)path_len);
    path[path_len] = '\0';
    if (max_strokes <= 0) max_strokes = 140;
    if (max_strokes > 400) max_strokes = 400;

    int slot_idx = -1;
    for (int i = 0; i < MAX_RASTER_SLOTS; i++) {
        if (!g_rasters[i].in_use) { slot_idx = i; break; }
    }
    if (slot_idx < 0) return -2;

    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file(path, &err);
    if (!pb) {
        if (err) g_error_free(err);
        return -3;
    }

    int orig_w = gdk_pixbuf_get_width(pb);
    int orig_h = gdk_pixbuf_get_height(pb);
    int n_ch = gdk_pixbuf_get_n_channels(pb);
    int rowstride = gdk_pixbuf_get_rowstride(pb);
    const guchar *pixels = gdk_pixbuf_get_pixels(pb);

    // Aspect-ratio fit into (dst_x, dst_y, dst_w, dst_h)
    double sx = dst_w / (double)orig_w;
    double sy = dst_h / (double)orig_h;
    double fit_s = sx < sy ? sx : sy;
    double fit_w = (double)orig_w * fit_s;
    double fit_h = (double)orig_h * fit_s;
    double fit_x = dst_x + (dst_w - fit_w) * 0.5;
    double fit_y = dst_y + (dst_h - fit_h) * 0.5;

    // Build Cairo ARGB32 color surface with soft white-background alpha key
    // so pure white backgrounds blend seamlessly into the whiteboard grid.
    cairo_surface_t *csurf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, orig_w, orig_h);
    uint8_t *cdata = cairo_image_surface_get_data(csurf);
    int cstride = cairo_image_surface_get_stride(csurf);
    // Hema v2.0.0 Adaptive Corner-Sampled Background Estimation (handles cream, parchment & shaded paper!)
    int cx_pts[4] = { 2, orig_w > 4 ? orig_w - 3 : 0, 2, orig_w > 4 ? orig_w - 3 : 0 };
    int cy_pts[4] = { 2, 2, orig_h > 4 ? orig_h - 3 : 0, orig_h > 4 ? orig_h - 3 : 0 };
    double bg_r = 0.0, bg_g = 0.0, bg_b = 0.0;
    for (int ci = 0; ci < 4; ci++) {
        const guchar *cr = pixels + cy_pts[ci] * rowstride + cx_pts[ci] * n_ch;
        bg_r += (double)cr[0]; bg_g += (double)cr[1]; bg_b += (double)cr[2];
    }
    bg_r *= 0.25; bg_g *= 0.25; bg_b *= 0.25;
    double bg_lum = 0.299 * bg_r + 0.587 * bg_g + 0.114 * bg_b;
    int use_adaptive_bg = (bg_lum > 175.0) ? 1 : 0;

    for (int y = 0; y < orig_h; y++) {
        const guchar *src_row = pixels + y * rowstride;
        uint32_t *dst_row = (uint32_t *)(cdata + y * cstride);
        for (int x = 0; x < orig_w; x++) {
            uint8_t r = src_row[x * n_ch + 0];
            uint8_t g = src_row[x * n_ch + 1];
            uint8_t b = src_row[x * n_ch + 2];
            uint8_t a = (n_ch >= 4) ? src_row[x * n_ch + 3] : 255;

            // 1. Soft pure-white key
            int min_c = r < g ? (r < b ? r : b) : (g < b ? g : b);
            int max_c = r > g ? (r > b ? r : b) : (g > b ? g : b);
            double ka = 1.0;
            if (min_c > 236 && (max_c - min_c) < 18) {
                double t = (252.0 - (double)min_c) / 16.0;
                if (t < 0.0) t = 0.0;
                if (t > 1.0) t = 1.0;
                if (t < ka) ka = t;
            }
            // 2. Adaptive corner-sampled background key for cream/shaded paper
            if (use_adaptive_bg) {
                double dr = (double)r - bg_r;
                double dg = (double)g - bg_g;
                double db = (double)b - bg_b;
                double dist = sqrt(dr * dr + dg * dg + db * db);
                if (dist < 46.0) {
                    double t = (dist - 20.0) / 26.0;
                    if (t < 0.0) t = 0.0;
                    if (t > 1.0) t = 1.0;
                    if (t < ka) ka = t;
                }
            }
            a = (uint8_t)((double)a * ka);

            // Premultiply for Cairo ARGB32
            uint32_t pr = ((uint32_t)r * a + 127) / 255;
            uint32_t pg = ((uint32_t)g * a + 127) / 255;
            uint32_t pb_c = ((uint32_t)b * a + 127) / 255;
            dst_row[x] = ((uint32_t)a << 24) | (pr << 16) | (pg << 8) | pb_c;
        }
    }
    cairo_surface_mark_dirty(csurf);

    // Downscale to analysis grid (max dim 520px) for fast, noise-free Canny edge extraction
    int aw = orig_w, ah = orig_h;
    int max_dim = 520;
    if (aw > max_dim || ah > max_dim) {
        if (aw >= ah) {
            ah = (int)llround((double)ah * (double)max_dim / (double)aw);
            aw = max_dim;
        } else {
            aw = (int)llround((double)aw * (double)max_dim / (double)ah);
            ah = max_dim;
        }
    }
    if (aw < 16) aw = 16;
    if (ah < 16) ah = 16;

    GdkPixbuf *small = gdk_pixbuf_scale_simple(pb, aw, ah, GDK_INTERP_BILINEAR);
    g_object_unref(pb);
    if (!small) {
        cairo_surface_destroy(csurf);
        return -4;
    }

    int snch = gdk_pixbuf_get_n_channels(small);
    int srs = gdk_pixbuf_get_rowstride(small);
    const guchar *spx = gdk_pixbuf_get_pixels(small);

    float *gray = (float *)calloc((size_t)(aw * ah), sizeof(float));
    float *blur = (float *)calloc((size_t)(aw * ah), sizeof(float));
    float *mag  = (float *)calloc((size_t)(aw * ah), sizeof(float));
    uint8_t *dir = (uint8_t *)calloc((size_t)(aw * ah), sizeof(uint8_t));
    uint8_t *edge = (uint8_t *)calloc((size_t)(aw * ah), sizeof(uint8_t));

    for (int y = 0; y < ah; y++) {
        const guchar *row = spx + y * srs;
        for (int x = 0; x < aw; x++) {
            float r = row[x * snch + 0];
            float g = row[x * snch + 1];
            float b = row[x * snch + 2];
            float a = (snch >= 4) ? (row[x * snch + 3] / 255.0f) : 1.0f;
            // Composite on white before grayscale
            float lum = (0.299f * r + 0.587f * g + 0.114f * b) * a + 255.0f * (1.0f - a);
            gray[y * aw + x] = lum;
        }
    }
    g_object_unref(small);

    // 3x3 Gaussian blur
    for (int y = 1; y < ah - 1; y++) {
        for (int x = 1; x < aw - 1; x++) {
            float v =
                gray[(y - 1) * aw + (x - 1)] * 1.0f + gray[(y - 1) * aw + x] * 2.0f + gray[(y - 1) * aw + (x + 1)] * 1.0f +
                gray[y * aw + (x - 1)]       * 2.0f + gray[y * aw + x]       * 4.0f + gray[y * aw + (x + 1)]       * 2.0f +
                gray[(y + 1) * aw + (x - 1)] * 1.0f + gray[(y + 1) * aw + x] * 2.0f + gray[(y + 1) * aw + (x + 1)] * 1.0f;
            blur[y * aw + x] = v / 16.0f;
        }
    }

    // Sobel gradient + quantized direction
    for (int y = 2; y < ah - 2; y++) {
        for (int x = 2; x < aw - 2; x++) {
            float gx =
                -blur[(y - 1) * aw + (x - 1)] + blur[(y - 1) * aw + (x + 1)]
                -2.0f * blur[y * aw + (x - 1)] + 2.0f * blur[y * aw + (x + 1)]
                -blur[(y + 1) * aw + (x - 1)] + blur[(y + 1) * aw + (x + 1)];
            float gy =
                -blur[(y - 1) * aw + (x - 1)] - 2.0f * blur[(y - 1) * aw + x] - blur[(y - 1) * aw + (x + 1)]
                +blur[(y + 1) * aw + (x - 1)] + 2.0f * blur[(y + 1) * aw + x] + blur[(y + 1) * aw + (x + 1)];
            mag[y * aw + x] = sqrtf(gx * gx + gy * gy);
            float ang = atan2f(gy, gx) * 57.2957795f;
            if (ang < 0.0f) ang += 180.0f;
            uint8_t d = 0;
            if ((ang >= 22.5f && ang < 67.5f)) d = 1;
            else if (ang >= 67.5f && ang < 112.5f) d = 2;
            else if (ang >= 112.5f && ang < 157.5f) d = 3;
            dir[y * aw + x] = d;
        }
    }

    // Non-maximum suppression + hysteresis thresholds
    float high_t = 115.0f;
    float low_t  = 48.0f;
    for (int y = 2; y < ah - 2; y++) {
        for (int x = 2; x < aw - 2; x++) {
            int idx = y * aw + x;
            float m = mag[idx];
            if (m < low_t) continue;
            float n1 = 0.0f, n2 = 0.0f;
            switch (dir[idx]) {
                case 0: n1 = mag[idx - 1];      n2 = mag[idx + 1];      break;
                case 1: n1 = mag[idx - aw + 1]; n2 = mag[idx + aw - 1]; break;
                case 2: n1 = mag[idx - aw];     n2 = mag[idx + aw];     break;
                default: n1 = mag[idx - aw - 1]; n2 = mag[idx + aw + 1]; break;
            }
            if (m >= n1 && m >= n2) {
                edge[idx] = (m >= high_t) ? 2 : 1;
            }
        }
    }

    // Hysteresis propagation (3 passes)
    for (int pass = 0; pass < 3; pass++) {
        for (int y = 2; y < ah - 2; y++) {
            for (int x = 2; x < aw - 2; x++) {
                int idx = y * aw + x;
                if (edge[idx] == 1) {
                    if (edge[idx - aw - 1] == 2 || edge[idx - aw] == 2 || edge[idx - aw + 1] == 2 ||
                        edge[idx - 1] == 2      ||                        edge[idx + 1] == 2 ||
                        edge[idx + aw - 1] == 2 || edge[idx + aw] == 2 || edge[idx + aw + 1] == 2) {
                        edge[idx] = 2;
                    }
                }
            }
        }
    }

    // 8-connected contour chaining into raw polylines
    uint8_t *vis = (uint8_t *)calloc((size_t)(aw * ah), sizeof(uint8_t));
    int raw_cap = 2048;
    TracedStroke *raw = (TracedStroke *)calloc((size_t)raw_cap, sizeof(TracedStroke));
    int raw_n = 0;

    static const int dx8[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
    static const int dy8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };

    double *tmp_xy = (double *)malloc((size_t)(aw * ah) * 2 * sizeof(double));
    uint8_t *keep = (uint8_t *)malloc((size_t)(aw * ah) * sizeof(uint8_t));

    double map_sx = fit_w / (double)aw;
    double map_sy = fit_h / (double)ah;

    for (int y = 2; y < ah - 2; y++) {
        for (int x = 2; x < aw - 2; x++) {
            int start_idx = y * aw + x;
            if (edge[start_idx] != 2 || vis[start_idx]) continue;

            int cx = x, cy = y;
            int prev_dir = -1;
            int cnt = 0;
            while (cnt < 4000) {
                vis[cy * aw + cx] = 1;
                tmp_xy[cnt * 2]     = (double)cx;
                tmp_xy[cnt * 2 + 1] = (double)cy;
                cnt++;

                // Prefer continuing along previous direction for smooth curves
                int best_k = -1;
                int best_score = 999;
                for (int k = 0; k < 8; k++) {
                    int nx = cx + dx8[k];
                    int ny = cy + dy8[k];
                    if (nx < 2 || nx >= aw - 2 || ny < 2 || ny >= ah - 2) continue;
                    int nidx = ny * aw + nx;
                    if (edge[nidx] == 2 && !vis[nidx]) {
                        int turn = 0;
                        if (prev_dir >= 0) {
                            turn = abs(k - prev_dir);
                            if (turn > 4) turn = 8 - turn;
                        }
                        if (turn < best_score) {
                            best_score = turn;
                            best_k = k;
                        }
                    }
                }
                if (best_k < 0) break;
                cx += dx8[best_k];
                cy += dy8[best_k];
                prev_dir = best_k;
            }

            if (cnt < 8) continue;

            // Simplify polyline with Ramer-Douglas-Peucker (epsilon = 1.65px)
            memset(keep, 0, (size_t)cnt);
            keep[0] = 1;
            keep[cnt - 1] = 1;
            rdp_recurse(tmp_xy, 0, cnt - 1, 1.65, keep);

            int kept = 0;
            for (int i = 0; i < cnt; i++) if (keep[i]) kept++;
            if (kept < 2) continue;

            double *sxy = (double *)malloc((size_t)(kept * 2) * sizeof(double));
            int out_i = 0;
            double total_len = 0.0;
            for (int i = 0; i < cnt; i++) {
                if (!keep[i]) continue;
                double sx_pt = fit_x + tmp_xy[i * 2] * map_sx;
                double sy_pt = fit_y + tmp_xy[i * 2 + 1] * map_sy;
                sxy[out_i * 2] = sx_pt;
                sxy[out_i * 2 + 1] = sy_pt;
                if (out_i > 0) {
                    total_len += hypot(sx_pt - sxy[(out_i - 1) * 2], sy_pt - sxy[(out_i - 1) * 2 + 1]);
                }
                out_i++;
            }
            if (total_len < 18.0) {
                free(sxy);
                continue;
            }

            if (raw_n >= raw_cap) {
                raw_cap *= 2;
                raw = (TracedStroke *)realloc(raw, (size_t)raw_cap * sizeof(TracedStroke));
            }
            raw[raw_n].xy = sxy;
            raw[raw_n].n_pts = kept;
            raw[raw_n].arc_len = total_len;
            raw_n++;
        }
    }

    free(gray); free(blur); free(mag); free(dir); free(edge); free(vis); free(tmp_xy); free(keep);

    // Keep the longest max_strokes structural contours
    qsort(raw, (size_t)raw_n, sizeof(TracedStroke), cmp_stroke_len_desc);
    int keep_n = raw_n < max_strokes ? raw_n : max_strokes;
    for (int i = keep_n; i < raw_n; i++) {
        free(raw[i].xy);
    }

    // Order kept strokes using nearest-neighbor chaining (reversing strokes when closer)
    // so the studio hand flows smoothly across the artwork without erratic jumping.
    TracedStroke *ordered = (TracedStroke *)calloc((size_t)(keep_n > 0 ? keep_n : 1), sizeof(TracedStroke));
    uint8_t *used = (uint8_t *)calloc((size_t)(keep_n > 0 ? keep_n : 1), sizeof(uint8_t));
    double cur_x = fit_x + fit_w * 0.25;
    double cur_y = fit_y + fit_h * 0.25;
    for (int step = 0; step < keep_n; step++) {
        int best_i = -1;
        int best_rev = 0;
        double best_d = 1e18;
        for (int i = 0; i < keep_n; i++) {
            if (used[i]) continue;
            double sx0 = raw[i].xy[0], sy0 = raw[i].xy[1];
            double sx1 = raw[i].xy[(raw[i].n_pts - 1) * 2], sy1 = raw[i].xy[(raw[i].n_pts - 1) * 2 + 1];
            double d0 = hypot(sx0 - cur_x, sy0 - cur_y);
            double d1 = hypot(sx1 - cur_x, sy1 - cur_y);
            if (d0 < best_d) { best_d = d0; best_i = i; best_rev = 0; }
            if (d1 < best_d) { best_d = d1; best_i = i; best_rev = 1; }
        }
        if (best_i < 0) break;
        used[best_i] = 1;
        TracedStroke st = raw[best_i];
        if (best_rev) {
            for (int a = 0, b = st.n_pts - 1; a < b; a++, b--) {
                double tx = st.xy[a * 2], ty = st.xy[a * 2 + 1];
                st.xy[a * 2] = st.xy[b * 2]; st.xy[a * 2 + 1] = st.xy[b * 2 + 1];
                st.xy[b * 2] = tx;           st.xy[b * 2 + 1] = ty;
            }
        }
        ordered[step] = st;
        cur_x = st.xy[(st.n_pts - 1) * 2];
        cur_y = st.xy[(st.n_pts - 1) * 2 + 1];
    }
    free(used);
    free(raw);

    RasterDoodleSlot *slot = &g_rasters[slot_idx];
    slot->in_use = 1;
    slot->color_surf = csurf;
    slot->img_w = orig_w;
    slot->img_h = orig_h;
    slot->fit_x = fit_x;
    slot->fit_y = fit_y;
    slot->fit_w = fit_w;
    slot->fit_h = fit_h;
    slot->strokes = ordered;
    slot->n_strokes = keep_n;
    fprintf(stderr, "[hema-raster] loaded %dx%d -> traced %d contours (raw=%d)\n", orig_w, orig_h, keep_n, raw_n);
    return slot_idx;
}

int32_t hema_raster_stroke_count(int32_t handle) {
    if (handle < 0 || handle >= MAX_RASTER_SLOTS || !g_rasters[handle].in_use) return 0;
    return g_rasters[handle].n_strokes;
}

int32_t hema_raster_stroke_len(int32_t handle, int32_t idx) {
    if (handle < 0 || handle >= MAX_RASTER_SLOTS || !g_rasters[handle].in_use) return 0;
    if (idx < 0 || idx >= g_rasters[handle].n_strokes) return 0;
    return g_rasters[handle].strokes[idx].n_pts;
}

int32_t hema_raster_stroke_copy(int32_t handle, int32_t idx, double *out_xy, int32_t cap_doubles) {
    if (handle < 0 || handle >= MAX_RASTER_SLOTS || !g_rasters[handle].in_use || !out_xy) return 0;
    if (idx < 0 || idx >= g_rasters[handle].n_strokes) return 0;
    TracedStroke *st = &g_rasters[handle].strokes[idx];
    int32_t n = st->n_pts * 2;
    if (n > cap_doubles) n = cap_doubles;
    memcpy(out_xy, st->xy, (size_t)n * sizeof(double));
    return n;
}

// Draws the original colored raster image with a smooth diagonal brush-reveal sweep (0.0 -> 1.0)
int32_t hema_raster_draw_color_reveal(int32_t surf_handle, int32_t raster_handle, double progress, double alpha) {
    if (raster_handle < 0 || raster_handle >= MAX_RASTER_SLOTS || !g_rasters[raster_handle].in_use) return -1;
    if (progress <= 0.001 || alpha <= 0.001) return 0;
    if (progress > 1.0) progress = 1.0;

    cairo_t *cr = NULL;
    if (hema_internal_get_cairo_ctx(surf_handle, &cr) != 0 || !cr) return -2;

    RasterDoodleSlot *slot = &g_rasters[raster_handle];
    cairo_save(cr);

    // Build a smooth diagonal linear-gradient alpha mask across the fitted image bounds
    double x0 = slot->fit_x;
    double y0 = slot->fit_y;
    double x1 = slot->fit_x + slot->fit_w;
    double y1 = slot->fit_y + slot->fit_h;

    cairo_translate(cr, slot->fit_x, slot->fit_y);
    cairo_scale(cr, slot->fit_w / (double)slot->img_w, slot->fit_h / (double)slot->img_h);
    cairo_set_source_surface(cr, slot->color_surf, 0.0, 0.0);

    if (progress >= 0.999) {
        cairo_paint_with_alpha(cr, alpha);
    } else {
        // Diagonal brush wipe in image space
        double iw = (double)slot->img_w;
        double ih = (double)slot->img_h;
        cairo_pattern_t *mask = cairo_pattern_create_linear(0.0, 0.0, iw, ih * 0.65);
        double band = 0.14;
        double p_end = progress * (1.0 + band);
        double p_start = p_end - band;
        if (p_start < 0.0) p_start = 0.0;
        if (p_end > 1.0) p_end = 1.0;
        cairo_pattern_add_color_stop_rgba(mask, 0.0, 0, 0, 0, alpha);
        cairo_pattern_add_color_stop_rgba(mask, p_start, 0, 0, 0, alpha);
        cairo_pattern_add_color_stop_rgba(mask, p_end, 0, 0, 0, 0.0);
        cairo_pattern_add_color_stop_rgba(mask, 1.0, 0, 0, 0, 0.0);
        cairo_mask(cr, mask);
        cairo_pattern_destroy(mask);
    }

    (void)x0; (void)y0; (void)x1; (void)y1;
    cairo_restore(cr);
    return 0;
}

int32_t hema_raster_close(int32_t handle) {
    if (handle < 0 || handle >= MAX_RASTER_SLOTS) return -1;
    free_raster_slot(&g_rasters[handle]);
    return 0;
}

double hema_raster_stroke_pt_x(int32_t handle, int32_t idx, int32_t pt) {
    if (handle < 0 || handle >= MAX_RASTER_SLOTS || !g_rasters[handle].in_use) return 0.0;
    if (idx < 0 || idx >= g_rasters[handle].n_strokes) return 0.0;
    TracedStroke *st = &g_rasters[handle].strokes[idx];
    if (pt < 0 || pt >= st->n_pts) return 0.0;
    return st->xy[pt * 2];
}

double hema_raster_stroke_pt_y(int32_t handle, int32_t idx, int32_t pt) {
    if (handle < 0 || handle >= MAX_RASTER_SLOTS || !g_rasters[handle].in_use) return 0.0;
    if (idx < 0 || idx >= g_rasters[handle].n_strokes) return 0.0;
    TracedStroke *st = &g_rasters[handle].strokes[idx];
    if (pt < 0 || pt >= st->n_pts) return 0.0;
    return st->xy[pt * 2 + 1];
}

int32_t hema_raster_draw_puppet(
    int32_t surf_handle,
    int32_t raster_handle,
    double cx, double cy,
    double scale_x, double scale_y,
    double angle_rad,
    double alpha
) {
    if (raster_handle < 0 || raster_handle >= MAX_RASTER_SLOTS || !g_rasters[raster_handle].in_use) return -1;
    if (alpha <= 0.001) return 0;
    cairo_t *cr = NULL;
    if (hema_internal_get_cairo_ctx(surf_handle, &cr) != 0 || !cr) return -2;
    RasterDoodleSlot *slot = &g_rasters[raster_handle];
    if (!slot->color_surf) return -1;

    double sx = slot->fit_w / (double)slot->img_w;
    double sy = slot->fit_h / (double)slot->img_h;
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_rotate(cr, angle_rad);
    cairo_scale(cr, scale_x * sx, scale_y * sy);
    cairo_translate(cr, -slot->img_w * 0.5, -slot->img_h * 0.5);
    cairo_set_source_surface(cr, slot->color_surf, 0.0, 0.0);
    cairo_paint_with_alpha(cr, alpha);
    cairo_restore(cr);
    return 0;
}
