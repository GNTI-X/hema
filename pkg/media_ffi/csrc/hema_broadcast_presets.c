// =============================================================================
// HEMA v3.1.0 Broadcast Presets Extension
// Complete implementation of all 6 Master Specification Presets & Primitives:
//   1. Real-Time 24-Band Logarithmic Audio FFT Analyzer (for Academy & Music)
//   2. Vocal-Band (300Hz-3400Hz) Pause Auto-Sync
//   3. Preset 1: Apple Liquid Glass Breaking News Ticker + Lower-Third Lift
//   4. Preset 2: Comparative Architecture Matrix (3-Col) & Radial KPI Donuts
//   5. Preset 3: HEMA Discovery Scale Cards (4 Vector Hairline Diagrams)
//   6. Preset 4: HEMA Academy V3 Illustrated Lecture (5 Flat-Matte Spreads + 16-Bar FFT)
//   7. Preset 5: Station Idents & Promos (Dark Obsidian Africa Arcs + Kinetic Glass)
//   8. Preset 6: HEMA Music Videos (5-Zone Real-Time Lyrics + Mirrored FFT Equalizer)
// =============================================================================

static double g_hb_ticker_lift = 0.0;

// -----------------------------------------------------------------------------
// A. REAL-TIME 24-BAND LOGARITHMIC AUDIO FFT ANALYZER (Pure C99 Goertzel Bank)
// -----------------------------------------------------------------------------
typedef struct {
    int num_frames;
    int num_bands;
    float *bands; // [num_frames * num_bands], normalized 0.0..1.0
} HbAudioFft;

static HbAudioFft *hb_compute_audio_fft(const float *mix_buf, int total_aud_frames, int fps, int total_frames) {
    HbAudioFft *fft = (HbAudioFft *)calloc(1, sizeof(HbAudioFft));
    fft->num_frames = total_frames;
    fft->num_bands = 24;
    fft->bands = (float *)calloc((size_t)total_frames * 24, sizeof(float));
    if (!mix_buf || total_aud_frames <= 0 || total_frames <= 0) return fft;

    const double sr = 48000.0;
    const int win_n = 512;
    double freqs[24];
    double coeffs[24];
    for (int b = 0; b < 24; b++) {
        double frac = (double)b / 23.0;
        freqs[b] = 65.0 * pow(160.0, frac); // 65 Hz .. 10.4 kHz logarithmic
        double omega = 2.0 * M_PI * freqs[b] / sr;
        coeffs[b] = 2.0 * cos(omega);
    }

    // Precompute Hann window
    float hann[512];
    for (int n = 0; n < win_n; n++) {
        hann[n] = (float)(0.5 * (1.0 - cos(2.0 * M_PI * (double)n / (double)(win_n - 1))));
    }

    float max_val = 1e-4f;
    for (int f = 0; f < total_frames; f++) {
        int center = (int)(((double)f + 0.5) * sr / (double)fps);
        int start = center - win_n / 2;
        if (start < 0) start = 0;
        if (start + win_n > total_aud_frames) start = total_aud_frames - win_n;
        if (start < 0) continue;

        float mono[512];
        for (int n = 0; n < win_n; n++) {
            int idx = (start + n) * 2;
            mono[n] = 0.5f * (mix_buf[idx] + mix_buf[idx + 1]) * hann[n];
        }

        for (int b = 0; b < 24; b++) {
            double c = coeffs[b];
            double s0 = 0.0, s1 = 0.0, s2 = 0.0;
            for (int n = 0; n < win_n; n++) {
                s0 = mono[n] + c * s1 - s2;
                s2 = s1;
                s1 = s0;
            }
            double power = s1 * s1 + s2 * s2 - c * s1 * s2;
            if (power < 0.0) power = 0.0;
            // Perceptual tilt + log compression
            float mag = (float)(sqrt(power) * (1.0 + 0.06 * b));
            mag = log1pf(mag * 0.35f);
            fft->bands[f * 24 + b] = mag;
            if (mag > max_val) max_val = mag;
        }
    }

    // Normalize & smooth temporally (crisp attack, graceful release)
    float prev[24] = {0};
    float norm = (max_val > 1e-4f) ? (1.0f / (max_val * 0.85f)) : 1.0f;
    for (int f = 0; f < total_frames; f++) {
        for (int b = 0; b < 24; b++) {
            float v = fft->bands[f * 24 + b] * norm;
            if (v > 1.0f) v = 1.0f;
            float sm = (v > prev[b]) ? (prev[b] + (v - prev[b]) * 0.58f)
                                     : (prev[b] + (v - prev[b]) * 0.24f);
            prev[b] = sm;
            fft->bands[f * 24 + b] = sm;
        }
    }
    return fft;
}

static void hb_free_audio_fft(HbAudioFft *fft) {
    if (!fft) return;
    free(fft->bands);
    free(fft);
}

// -----------------------------------------------------------------------------
// B. VOCAL-BAND (300Hz-3400Hz) PAUSE AUTO-SYNC
// -----------------------------------------------------------------------------
static void hb_snap_scenes_to_pauses(HbjVal *scenes, const float *vo_buf, int vo_frames, double intro_lead) {
    if (!scenes || scenes->type != HBJ_ARR || scenes->count < 2 || !vo_buf || vo_frames < 4800) return;
    const int hop = 2400; // 50ms windows
    int nwin = vo_frames / hop;
    if (nwin < 8) return;

    float *rms = (float *)calloc((size_t)nwin, sizeof(float));
    double hp_prev_x = 0.0, hp_prev_y = 0.0, lp_prev_y = 0.0;
    const double hp_a = 0.962; // ~300 Hz high-pass at 48kHz
    const double lp_a = 0.308; // ~3400 Hz low-pass at 48kHz
    double global_sum = 0.0;

    for (int w = 0; w < nwin; w++) {
        double sq = 0.0;
        for (int i = 0; i < hop; i++) {
            int idx = (w * hop + i) * 2;
            double x = 0.5 * (vo_buf[idx] + vo_buf[idx + 1]);
            double hp = hp_a * (hp_prev_y + x - hp_prev_x);
            hp_prev_x = x; hp_prev_y = hp;
            double bp = lp_prev_y + lp_a * (hp - lp_prev_y);
            lp_prev_y = bp;
            sq += bp * bp;
        }
        rms[w] = (float)sqrt(sq / (double)hop);
        global_sum += rms[w];
    }
    float thresh = (float)((global_sum / (double)nwin) * 0.22);

    // Find pause valley centers (>= 0.28s = 6 consecutive 50ms windows below thresh)
    double pauses[256];
    int npauses = 0;
    int run = 0;
    for (int w = 0; w < nwin; w++) {
        if (rms[w] < thresh) {
            run++;
        } else {
            if (run >= 6 && npauses < 256) {
                double mid_w = (double)(w - run / 2);
                pauses[npauses++] = intro_lead + mid_w * 0.05;
            }
            run = 0;
        }
    }
    free(rms);
    if (npauses == 0) return;

    // Snap internal scene boundaries within +/- 3.0s
    for (int i = 1; i < scenes->count; i++) {
        HbjVal *prev_sc = scenes->items[i - 1];
        HbjVal *cur_sc = scenes->items[i];
        HbjVal *s_node = hbj_get(cur_sc, "start_sec");
        HbjVal *pe_node = hbj_get(prev_sc, "end_sec");
        if (!s_node || !pe_node) continue;
        double orig = s_node->nval;
        double best_t = orig;
        double best_d = 3.0;
        for (int p = 0; p < npauses; p++) {
            double d = fabs(pauses[p] - orig);
            if (d < best_d) { best_d = d; best_t = pauses[p]; }
        }
        if (best_t != orig) {
            s_node->nval = best_t;
            pe_node->nval = best_t;
        }
    }
}

// -----------------------------------------------------------------------------
// C. PRESET 1: APPLE LIQUID GLASS BREAKING NEWS TICKER
// -----------------------------------------------------------------------------
static void hb_draw_breaking_ticker(cairo_t *cr, const HbjVal *brand, const HbjVal *ticker, double t_s, double alpha) {
    if (!ticker || alpha <= 0.001) return;
    double margin = hbj_num(brand, "safe_margin_px", 108.0);
    double tx = margin;
    double tw = 1920.0 - 2.0 * margin;
    double th = 42.0;
    double ty = 1080.0 - 42.0 - th; // bottom: 42px inside safe zone

    hb_draw_liquid_glass(cr, tx, ty, tw, th, 21.0, 0, alpha);

    // Badge pill (muted crimson #991B1B or HEMA green #166534)
    const char *badge = hbj_str(ticker, "badge", "BREAKING");
    const char *bcol = hbj_str(ticker, "badge_color", "#991B1B");
    double br, bg, bb, ba;
    hb_parse_hex(bcol, &br, &bg, &bb, &ba);

    double bw = hb_measure_text_w(cr, badge, "Inter Bold 12") + 38.0;
    if (bw < 104.0) bw = 104.0;
    cairo_save(cr);
    hb_rounded_rect(cr, tx + 5.0, ty + 5.0, bw, th - 10.0, 16.0);
    cairo_set_source_rgba(cr, br, bg, bb, 0.95 * alpha);
    cairo_fill(cr);
    // Subtle pulsing live indicator dot
    double pulse = 0.65 + 0.35 * sin(t_s * 5.0);
    cairo_arc(cr, tx + 19.0, ty + th * 0.5, 4.0, 0, 2.0 * M_PI);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, pulse * alpha);
    cairo_fill(cr);
    cairo_restore(cr);

    hb_draw_text(cr, badge, "Inter Bold 12", tx + 30.0, ty + 12.5, bw - 24.0, 0, 1.0, 1.0, 1.0, alpha, 1.0);

    // Concatenate ticker items into one seamless scrolling marquee string
    HbjVal *items = hbj_get(ticker, "items");
    char marquee[4096];
    marquee[0] = '\0';
    if (items && items->type == HBJ_ARR && items->count > 0) {
        size_t pos = 0;
        for (int i = 0; i < items->count; i++) {
            const char *it = (items->items[i] && items->items[i]->sval) ? items->items[i]->sval : "";
            if (!it[0]) continue;
            int n = snprintf(marquee + pos, sizeof(marquee) - pos, "%s   \xE2\x80\xA2   ", it);
            if (n > 0 && pos + (size_t)n < sizeof(marquee)) pos += (size_t)n;
        }
    }
    if (!marquee[0]) snprintf(marquee, sizeof(marquee), "HEMA NEWS DESK LIVE   \xE2\x80\xA2   ");

    double speed = hbj_num(ticker, "speed_px_sec", 108.0);
    double clip_x = tx + bw + 18.0;
    double clip_w = tw - bw - 34.0;
    double text_w = hb_measure_text_w(cr, marquee, "Inter Medium 14");
    if (text_w < 200.0) text_w = 200.0;
    double scroll_x = fmod(t_s * speed, text_w);

    cairo_save(cr);
    cairo_rectangle(cr, clip_x, ty + 4.0, clip_w, th - 8.0);
    cairo_clip(cr);
    // Draw two tiled copies for seamless infinite wrap
    double start_x = clip_x - scroll_x;
    while (start_x < clip_x + clip_w) {
        hb_draw_text(cr, marquee, "Inter Medium 14", start_x, ty + 11.5, text_w + 40.0, 0, 0.96, 0.97, 0.98, alpha, 1.0);
        start_x += text_w;
    }
    cairo_restore(cr);
}

// -----------------------------------------------------------------------------
// D. PRESET 2 EXTRA BOARDS: COMPARATIVE 3-COL MATRIX & RADIAL DONUT KPIs
// -----------------------------------------------------------------------------
static void hb_draw_board_comparative_matrix(cairo_t *cr, const HbjVal *scene, double margin, double rule_y, double scene_t, double alpha) {
    HbjVal *cols = hbj_get(scene, "columns");
    if (!cols || cols->type != HBJ_ARR || cols->count <= 0) return;
    int nc = cols->count > 3 ? 3 : cols->count;
    double total_w = 1920.0 - 2.0 * margin;
    double col_w = total_w / (double)nc;
    double top_y = rule_y + 30.0;
    double bot_y = 956.0;

    for (int c = 0; c < nc; c++) {
        HbjVal *col = cols->items[c];
        double cx = margin + c * col_w;
        double pad_l = (c == 0) ? 0.0 : 32.0;
        double pad_r = (c == nc - 1) ? 0.0 : 32.0;
        double inner_x = cx + pad_l;
        double inner_w = col_w - pad_l - pad_r;
        double col_a = alpha * hb_ease_out_cubic(hb_clamp((scene_t - 0.12 * c) / 0.45, 0.0, 1.0));

        // Vertical hairline divider between columns
        if (c > 0) {
            cairo_save(cr);
            cairo_move_to(cr, cx, top_y);
            cairo_line_to(cr, cx, bot_y);
            cairo_set_source_rgba(cr, 0.847, 0.835, 0.808, alpha);
            cairo_set_line_width(cr, 1.5);
            cairo_stroke(cr);
            cairo_restore(cr);
        }

        const char *tag = hbj_str(col, "tag", "");
        const char *title = hbj_str(col, "title", "");
        const char *accent = hbj_str(col, "color", "#166534");
        double ar, ag, ab, aa;
        hb_parse_hex(accent, &ar, &ag, &ab, &aa);

        // Top accent bar
        cairo_save(cr);
        cairo_set_source_rgba(cr, ar, ag, ab, col_a);
        cairo_rectangle(cr, inner_x, top_y, inner_w, 4.0);
        cairo_fill(cr);
        cairo_restore(cr);

        hb_draw_text(cr, tag, "DejaVu Sans Mono Bold 12", inner_x, top_y + 16.0, inner_w, 0, ar, ag, ab, col_a, 1.0);
        double th = hb_draw_text(cr, title, "Inter Display Bold 26", inner_x, top_y + 38.0, inner_w, 0, 0.078, 0.078, 0.075, col_a, 1.1);

        HbjVal *rows = hbj_get(col, "rows");
        double ry = top_y + 58.0 + th;
        if (rows && rows->type == HBJ_ARR) {
            for (int r = 0; r < rows->count && r < 6; r++) {
                HbjVal *rw = rows->items[r];
                const char *k = hbj_str(rw, "label", "");
                const char *v = hbj_str(rw, "value", "");
                cairo_save(cr);
                cairo_move_to(cr, inner_x, ry);
                cairo_line_to(cr, inner_x + inner_w, ry);
                cairo_set_source_rgba(cr, 0.847, 0.835, 0.808, 0.85 * col_a);
                cairo_set_line_width(cr, 1.0);
                cairo_stroke(cr);
                cairo_restore(cr);

                hb_draw_text(cr, k, "DejaVu Sans Mono Bold 11", inner_x, ry + 10.0, inner_w, 0, 0.42, 0.42, 0.40, col_a, 1.0);
                double vh = hb_draw_text(cr, v, "Plus Jakarta Sans 16", inner_x, ry + 29.0, inner_w, 0, 0.10, 0.10, 0.09, col_a, 1.25);
                ry += 44.0 + vh;
            }
        }
    }
}

static void hb_draw_board_donut_kpis(cairo_t *cr, const HbjVal *scene, double margin, double rule_y, double scene_t, double alpha) {
    HbjVal *donuts = hbj_get(scene, "donuts");
    if (!donuts || donuts->type != HBJ_ARR || donuts->count <= 0) return;
    int nd = donuts->count > 4 ? 4 : donuts->count;
    double total_w = 1920.0 - 2.0 * margin;
    double cell_w = total_w / (double)nd;
    double cy = rule_y + 240.0;
    double rad = 112.0;

    for (int i = 0; i < nd; i++) {
        HbjVal *d = donuts->items[i];
        double cx = margin + (i + 0.5) * cell_w;
        double pct = hb_clamp(hbj_num(d, "percent", 50.0) / 100.0, 0.0, 1.0);
        double anim = hb_ease_out_cubic(hb_clamp((scene_t - 0.15 * i) / 1.05, 0.0, 1.0));
        double sweep = pct * anim * 2.0 * M_PI;
        double r, g, b, a;
        hb_parse_hex(hbj_str(d, "color", "#166534"), &r, &g, &b, &a);

        // Background track ring
        cairo_save(cr);
        cairo_set_line_width(cr, 20.0);
        cairo_set_source_rgba(cr, 0.85, 0.84, 0.81, alpha);
        cairo_arc(cr, cx, cy, rad, 0, 2.0 * M_PI);
        cairo_stroke(cr);

        // Animated foreground arc
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_source_rgba(cr, r, g, b, alpha);
        cairo_arc(cr, cx, cy, rad, -M_PI * 0.5, -M_PI * 0.5 + sweep);
        cairo_stroke(cr);
        cairo_restore(cr);

        const char *val = hbj_str(d, "value", "");
        const char *lbl = hbj_str(d, "label", "");
        const char *sub = hbj_str(d, "detail", "");
        hb_draw_text(cr, val, "Inter Display Bold 42", cx - 100.0, cy - 28.0, 200.0, 1, 0.078, 0.078, 0.075, alpha, 1.0);
        hb_draw_text(cr, lbl, "Inter Bold 20", cx - cell_w * 0.44, cy + rad + 34.0, cell_w * 0.88, 1, 0.078, 0.078, 0.075, alpha, 1.15);
        hb_draw_text(cr, sub, "Plus Jakarta Sans 15", cx - cell_w * 0.44, cy + rad + 72.0, cell_w * 0.88, 1, 0.36, 0.36, 0.34, alpha, 1.25);
    }
}

// -----------------------------------------------------------------------------
// E. PRESET 3: HEMA DISCOVERY SCALE CARDS (4 Hairline Vector Diagrams)
// -----------------------------------------------------------------------------
static void hb_draw_discovery_scale_card(cairo_t *cr, const HbjVal *brand, const HbjVal *ov, double scene_t, double alpha) {
    double margin = hbj_num(brand, "safe_margin_px", 108.0);
    double enter = hb_ease_out_cubic(hb_clamp((scene_t - 0.15) / 0.55, 0.0, 1.0));
    double slide_y = (1.0 - enter) * 20.0;
    double card_a = alpha * enter;

    double cw = 580.0, ch = 264.0;
    const char *pos = hbj_str(ov, "position", "left");
    double cx = (strcmp(pos, "right") == 0) ? (1920.0 - margin - cw) : margin;
    double cy = 1080.0 - margin - ch - g_hb_ticker_lift + slide_y;

    hb_draw_liquid_glass(cr, cx, cy, cw, ch, 20.0, 0, card_a);

    // Left 180px monochrome hairline scientific diagram
    const char *diag = hbj_str(ov, "diagram", "scale_bar");
    double anim = hb_ease_out_cubic(hb_clamp((scene_t - 0.25) / 0.95, 0.0, 1.0));
    double dx = cx + 30.0, dy = cy + 36.0, dw = 170.0, dh = ch - 72.0;
    double dcx = dx + dw * 0.5, dcy = dy + dh * 0.5;

    cairo_save(cr);
    cairo_set_line_width(cr, 1.6);
    if (strcmp(diag, "concentric_rings") == 0) {
        for (int k = 1; k <= 4; k++) {
            double r = (18.0 * k) * anim;
            cairo_set_source_rgba(cr, 0.65, 0.95, 0.82, (k == 4 ? 0.9 : 0.35) * card_a);
            cairo_arc(cr, dcx, dcy, r, 0, 2.0 * M_PI);
            cairo_stroke(cr);
        }
        // Center dot + measurement ticks
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95 * card_a);
        cairo_arc(cr, dcx, dcy, 4.0, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_move_to(cr, dcx, dcy);
        cairo_line_to(cr, dcx + 72.0 * anim, dcy);
        cairo_stroke(cr);
    } else if (strcmp(diag, "orbit_arc") == 0) {
        // Dashed orbital path + glowing body
        double dashes[] = {4.0, 4.0};
        cairo_set_dash(cr, dashes, 2, 0.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.35 * card_a);
        cairo_save(cr);
        cairo_translate(cr, dcx, dcy);
        cairo_scale(cr, 1.0, 0.52);
        cairo_arc(cr, 0, 0, 74.0, 0, 2.0 * M_PI);
        cairo_stroke(cr);
        cairo_restore(cr);
        cairo_set_dash(cr, NULL, 0, 0.0);
        // Solid central sphere
        cairo_set_source_rgba(cr, 0.85, 0.61, 0.15, 0.95 * card_a);
        cairo_arc(cr, dcx - 22.0, dcy, 12.0, 0, 2.0 * M_PI);
        cairo_fill(cr);
        // Animated orbiting satellite along ellipse
        double ang = -0.6 + anim * 2.1;
        double ox = dcx + cos(ang) * 74.0;
        double oy = dcy + sin(ang) * 74.0 * 0.52;
        cairo_set_source_rgba(cr, 0.65, 0.95, 0.82, 0.95 * card_a);
        cairo_arc(cr, ox, oy, 5.5, 0, 2.0 * M_PI);
        cairo_fill(cr);
    } else if (strcmp(diag, "temp_spectrum") == 0) {
        // Vertical thermometer / kelvin hairline bar
        double bx = dcx - 8.0, by = dy + 12.0, bh = dh - 24.0;
        hb_rounded_rect(cr, bx, by, 16.0, bh, 8.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.22 * card_a);
        cairo_fill(cr);
        double fill_h = bh * 0.72 * anim;
        hb_rounded_rect(cr, bx + 2.0, by + bh - fill_h, 12.0, fill_h, 6.0);
        cairo_set_source_rgba(cr, 0.42, 0.82, 0.98, 0.92 * card_a);
        cairo_fill(cr);
        // Hairline tick marks
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.55 * card_a);
        for (int t = 0; t <= 4; t++) {
            double ty = by + (bh * t / 4.0);
            cairo_move_to(cr, bx + 22.0, ty);
            cairo_line_to(cr, bx + 36.0, ty);
            cairo_stroke(cr);
        }
    } else {
        // Default: "scale_bar" (architectural hairline ruler + hexagonal mirror / reference bar)
        double bar_y = dcy + 14.0;
        double len = (dw - 16.0) * anim;
        cairo_set_source_rgba(cr, 0.65, 0.95, 0.82, 0.95 * card_a);
        cairo_move_to(cr, dx + 8.0, bar_y);
        cairo_line_to(cr, dx + 8.0 + len, bar_y);
        cairo_stroke(cr);
        // End-cap vertical ticks
        cairo_move_to(cr, dx + 8.0, bar_y - 12.0);
        cairo_line_to(cr, dx + 8.0, bar_y + 12.0);
        cairo_move_to(cr, dx + 8.0 + len, bar_y - 12.0);
        cairo_line_to(cr, dx + 8.0 + len, bar_y + 12.0);
        cairo_stroke(cr);
        // Subtle 6-sided geometric reference above bar
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.55 * card_a);
        for (int k = 0; k < 6; k++) {
            double a0 = k * M_PI / 3.0 - M_PI / 6.0;
            double px = dcx + cos(a0) * 30.0 * anim;
            double py = dcy - 28.0 + sin(a0) * 30.0 * anim;
            if (k == 0) cairo_move_to(cr, px, py); else cairo_line_to(cr, px, py);
        }
        cairo_close_path(cr);
        cairo_stroke(cr);
    }

    // Vertical divider between diagram & metrics
    cairo_move_to(cr, cx + 216.0, cy + 28.0);
    cairo_line_to(cr, cx + 216.0, cy + ch - 28.0);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16 * card_a);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Right column: Kicker, Exact Tabular Measurement, Comparison Label
    const char *kicker = hbj_str(ov, "kicker", "PHYSICAL SCALE");
    const char *val = hbj_str(ov, "value", "6.5 m");
    const char *lbl = hbj_str(ov, "label", "");
    double tx = cx + 240.0;
    double tw = cw - 268.0;
    hb_draw_text(cr, kicker, "DejaVu Sans Mono Bold 12", tx, cy + 32.0, tw, 0, 0.655, 0.953, 0.816, card_a, 1.0);
    double vh = hb_draw_text(cr, val, "Inter Display Bold 48", tx, cy + 56.0, tw, 0, 1.0, 1.0, 1.0, card_a, 1.04);
    hb_draw_text(cr, lbl, "Plus Jakarta Sans 17", tx, cy + 72.0 + vh, tw, 0, 0.84, 0.87, 0.90, card_a, 1.28);
}

// -----------------------------------------------------------------------------
// F. PRESET 4: HEMA ACADEMY V3 ILLUSTRATED LECTURE (5 Flat-Matte Spreads + FFT)
// -----------------------------------------------------------------------------
static void hb_draw_spot_illustration(cairo_t *cr, const char *img_path, double x, double y, double w, double h, double scene_t, double alpha) {
    // Hairline #D8D5CE framed 4:3 spot illustration (photo or built-in Swiss pen-and-ink vector art)
    cairo_save(cr);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, alpha);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);

    if (img_path && img_path[0]) {
        int iw = 0, ih = 0;
        cairo_surface_t *img = hb_load_photo(img_path, &iw, &ih);
        if (img && iw > 0 && ih > 0) {
            cairo_save(cr);
            cairo_rectangle(cr, x, y, w, h);
            cairo_clip(cr);
            double sc = fmax(w / (double)iw, h / (double)ih);
            double ox = x + (w - iw * sc) * 0.5;
            double oy = y + (h - ih * sc) * 0.5;
            cairo_translate(cr, ox, oy);
            cairo_scale(cr, sc, sc);
            cairo_set_source_surface(cr, img, 0, 0);
            cairo_paint_with_alpha(cr, alpha);
            cairo_restore(cr);
        }
    } else {
        // Built-in flat matte Swiss architectural/academic pen-and-ink diagram in HEMA Green & Mineral Sage
        double cx = x + w * 0.5, cy = y + h * 0.5;
        double anim = hb_ease_out_cubic(hb_clamp(scene_t / 0.8, 0.0, 1.0));
        // Subtle Mineral Sage wash panel
        cairo_set_source_rgba(cr, 0.898, 0.918, 0.902, alpha);
        cairo_rectangle(cr, x + 28.0, y + 28.0, w - 56.0, h - 56.0);
        cairo_fill(cr);
        // Concentric alignment nodes (Constructive Alignment / Systems Triad)
        double r_big = fmin(w, h) * 0.29 * anim;
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, 0.85 * alpha);
        cairo_arc(cr, cx, cy, r_big, 0, 2.0 * M_PI);
        cairo_stroke(cr);
        // Inner triad vertices
        double vx[3], vy[3];
        for (int k = 0; k < 3; k++) {
            double ang = -M_PI * 0.5 + k * (2.0 * M_PI / 3.0);
            vx[k] = cx + cos(ang) * r_big;
            vy[k] = cy + sin(ang) * r_big;
        }
        cairo_move_to(cr, vx[0], vy[0]);
        cairo_line_to(cr, vx[1], vy[1]);
        cairo_line_to(cr, vx[2], vy[2]);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, 0.12 * alpha);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.078, 0.078, 0.075, 0.78 * alpha);
        cairo_stroke(cr);
        for (int k = 0; k < 3; k++) {
            cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, alpha);
            cairo_arc(cr, vx[k], vy[k], 9.0, 0, 2.0 * M_PI);
            cairo_fill(cr);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, alpha);
            cairo_arc(cr, vx[k], vy[k], 4.0, 0, 2.0 * M_PI);
            cairo_fill(cr);
        }
    }

    cairo_set_source_rgba(cr, 0.847, 0.835, 0.808, alpha);
    cairo_set_line_width(cr, 1.5);
    cairo_rectangle(cr, x + 0.75, y + 0.75, w - 1.5, h - 1.5);
    cairo_stroke(cr);
    cairo_restore(cr);
}

static void hb_draw_academy_lecture_scene(cairo_t *cr, const HbjVal *brand, const HbjVal *scene,
                                          double t_s, double total_dur, double scene_t, double alpha,
                                          const float *fft24) {
    double margin = hbj_num(brand, "safe_margin_px", 108.0);

    // 1. Flat Matte Lecture Stone (#F3F2EE) backdrop
    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.953, 0.949, 0.933, alpha);
    cairo_rectangle(cr, 0, 0, 1920, 1080);
    cairo_fill(cr);
    cairo_restore(cr);

    // 2. Persistent Top Header Bar (y: 0..96px)
    const char *logo_path = hbj_str(brand, "logo_path", "");
    const char *hdr_left = hbj_str(brand, "masthead_left", "HEMA ACADEMY / ILLUSTRATED LECTURE");
    const char *course_pill = hbj_str(scene, "course_pill", hbj_str(brand, "course_pill", "TEC 101 \xE2\x80\xA2 M1 \xE2\x80\xA2 L1"));
    const char *chap_pill = hbj_str(scene, "chapter_pill", "01 / OVERVIEW");

    hb_draw_emblem(cr, logo_path, margin + 16.0, 48.0, 32.0, alpha);
    hb_draw_text(cr, hdr_left, "DejaVu Sans Mono Bold 13", margin + 44.0, 39.0, 620.0, 0, 0.078, 0.078, 0.075, alpha, 1.0);

    // Right-side flat pills (#E5EAE6 chapter pill + #FFFFFF course pill with 1px #CBD4CE border)
    double ch_w = hb_measure_text_w(cr, chap_pill, "DejaVu Sans Mono Bold 12") + 34.0;
    double co_w = hb_measure_text_w(cr, course_pill, "DejaVu Sans Mono Bold 12") + 34.0;
    double ch_x = 1920.0 - margin - ch_w;
    double co_x = ch_x - 14.0 - co_w;

    cairo_save(cr);
    hb_rounded_rect(cr, co_x, 28.0, co_w, 38.0, 6.0);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, alpha);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.796, 0.831, 0.808, alpha);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    hb_rounded_rect(cr, ch_x, 28.0, ch_w, 38.0, 6.0);
    cairo_set_source_rgba(cr, 0.898, 0.918, 0.902, alpha);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.796, 0.831, 0.808, alpha);
    cairo_stroke(cr);

    // Header bottom hairline (#D8D5CE)
    cairo_move_to(cr, 0, 96.0);
    cairo_line_to(cr, 1920.0, 96.0);
    cairo_set_source_rgba(cr, 0.847, 0.835, 0.808, alpha);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);
    cairo_restore(cr);

    hb_draw_text(cr, course_pill, "DejaVu Sans Mono Bold 12", co_x + 17.0, 39.5, co_w - 20.0, 0, 0.16, 0.16, 0.15, alpha, 1.0);
    hb_draw_text(cr, chap_pill, "DejaVu Sans Mono Bold 12", ch_x + 17.0, 39.5, ch_w - 20.0, 0, 0.086, 0.396, 0.204, alpha, 1.0);

    // 3. Main Editorial Stage (y: 96..984px) across 5 Rotating Magazine Spreads
    const char *tmpl = hbj_str(scene, "template", "editorial_split_50_50");
    double stage_y = 140.0;
    double stage_w = 1920.0 - 2.0 * margin;

    if (strcmp(tmpl, "title_cover") == 0) {
        const char *kicker = hbj_str(scene, "kicker", "MODULE 01");
        const char *title = hbj_str(scene, "headline", "");
        const char *sub = hbj_str(scene, "subhead", "");
        const char *pres = hbj_str(scene, "presenter", hbj_str(brand, "presenter", "Amara"));
        double lw = 780.0;
        hb_draw_text(cr, kicker, "DejaVu Sans Mono Bold 14", margin, stage_y + 40.0, lw, 0, 0.086, 0.396, 0.204, alpha, 1.0);
        double th = hb_draw_text(cr, title, "Georgia Bold 58", margin, stage_y + 78.0, lw, 0, 0.078, 0.078, 0.075, alpha, 1.12);
        double sh = hb_draw_text(cr, sub, "Plus Jakarta Sans 24", margin, stage_y + 102.0 + th, lw, 0, 0.32, 0.32, 0.30, alpha, 1.32);

        char pline[128];
        snprintf(pline, sizeof(pline), "PRESENTER: %s", pres);
        cairo_save(cr);
        cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, alpha);
        cairo_rectangle(cr, margin, stage_y + 148.0 + th + sh, 44.0, 3.0);
        cairo_fill(cr);
        cairo_restore(cr);
        hb_draw_text(cr, pline, "DejaVu Sans Mono Bold 14", margin, stage_y + 166.0 + th + sh, lw, 0, 0.078, 0.078, 0.075, alpha, 1.0);

        // Right 4:3 framed illustration
        hb_draw_spot_illustration(cr, hbj_str(scene, "image_path", ""), margin + 840.0, stage_y + 40.0, 864.0, 648.0, scene_t, alpha);

    } else if (strcmp(tmpl, "pull_quote_synthesis") == 0) {
        const char *quote = hbj_str(scene, "quote", "");
        const char *attr = hbj_str(scene, "attribution", "");
        double qh = hb_draw_text(cr, quote, "Georgia Italic 42", margin + 36.0, stage_y + 40.0, stage_w - 80.0, 0, 0.078, 0.078, 0.075, alpha, 1.24);
        // Thick 4px #166534 left accent bar
        cairo_save(cr);
        cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, alpha);
        cairo_rectangle(cr, margin, stage_y + 44.0, 5.0, qh + 36.0);
        cairo_fill(cr);
        cairo_restore(cr);
        hb_draw_text(cr, attr, "DejaVu Sans Mono Bold 14", margin + 36.0, stage_y + 58.0 + qh, stage_w - 80.0, 0, 0.086, 0.396, 0.204, alpha, 1.0);

        HbjVal *pts = hbj_get(scene, "takeaways");
        double py = stage_y + 140.0 + qh;
        if (pts && pts->type == HBJ_ARR) {
            for (int i = 0; i < pts->count && i < 4; i++) {
                double pa = alpha * hb_ease_out_cubic(hb_clamp((scene_t - 0.15 * i) / 0.4, 0.0, 1.0));
                const char *pt = (pts->items[i] && pts->items[i]->sval) ? pts->items[i]->sval : "";
                cairo_save(cr);
                cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, pa);
                cairo_arc(cr, margin + 12.0, py + 15.0, 4.5, 0, 2.0 * M_PI);
                cairo_fill(cr);
                cairo_restore(cr);
                double ph = hb_draw_text(cr, pt, "Plus Jakarta Sans 24", margin + 34.0, py, stage_w - 60.0, 0, 0.14, 0.14, 0.13, pa, 1.3);
                py += ph + 22.0;
            }
        }

    } else if (strcmp(tmpl, "specimen_comparison") == 0) {
        const char *hl = hbj_str(scene, "headline", "");
        double hh = hb_draw_text(cr, hl, "Georgia Bold 42", margin, stage_y, stage_w, 0, 0.078, 0.078, 0.075, alpha, 1.1);
        double col_y = stage_y + hh + 34.0;
        double col_h = 940.0 - col_y;
        double col_w = (stage_w - 28.0) * 0.5;
        HbjVal *left_c = hbj_get(scene, "left");
        HbjVal *right_c = hbj_get(scene, "right");
        HbjVal *pair[2] = {left_c, right_c};
        for (int p = 0; p < 2; p++) {
            if (!pair[p]) continue;
            double px = margin + p * (col_w + 28.0);
            cairo_save(cr);
            if (p == 0) cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, alpha);
            else cairo_set_source_rgba(cr, 0.898, 0.918, 0.902, alpha);
            cairo_rectangle(cr, px, col_y, col_w, col_h);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.796, 0.831, 0.808, alpha);
            cairo_set_line_width(cr, 1.5);
            cairo_stroke(cr);
            cairo_restore(cr);

            hb_draw_text(cr, hbj_str(pair[p], "tag", ""), "DejaVu Sans Mono Bold 13", px + 36.0, col_y + 30.0, col_w - 72.0, 0, 0.086, 0.396, 0.204, alpha, 1.0);
            double th = hb_draw_text(cr, hbj_str(pair[p], "title", ""), "Georgia Bold 30", px + 36.0, col_y + 58.0, col_w - 72.0, 0, 0.078, 0.078, 0.075, alpha, 1.15);
            HbjVal *items = hbj_get(pair[p], "items");
            double iy = col_y + 82.0 + th;
            if (items && items->type == HBJ_ARR) {
                for (int k = 0; k < items->count && k < 5; k++) {
                    const char *it = (items->items[k] && items->items[k]->sval) ? items->items[k]->sval : "";
                    cairo_save(cr);
                    cairo_move_to(cr, px + 36.0, iy);
                    cairo_line_to(cr, px + col_w - 36.0, iy);
                    cairo_set_source_rgba(cr, 0.80, 0.81, 0.79, alpha);
                    cairo_set_line_width(cr, 1.0);
                    cairo_stroke(cr);
                    cairo_restore(cr);
                    double ih = hb_draw_text(cr, it, "Plus Jakarta Sans 20", px + 36.0, iy + 16.0, col_w - 72.0, 0, 0.14, 0.14, 0.13, alpha, 1.3);
                    iy += ih + 34.0;
                }
            }
        }

    } else if (strcmp(tmpl, "hairline_ledger") == 0) {
        const char *hl = hbj_str(scene, "headline", "");
        double hh = hb_draw_text(cr, hl, "Georgia Bold 44", margin, stage_y, stage_w, 0, 0.078, 0.078, 0.075, alpha, 1.1);
        HbjVal *rows = hbj_get(scene, "rows");
        double ry = stage_y + hh + 42.0;
        if (rows && rows->type == HBJ_ARR) {
            for (int r = 0; r < rows->count && r < 4; r++) {
                HbjVal *rw = rows->items[r];
                double ra = alpha * hb_ease_out_cubic(hb_clamp((scene_t - 0.16 * r) / 0.4, 0.0, 1.0));
                cairo_save(cr);
                cairo_move_to(cr, margin, ry);
                cairo_line_to(cr, 1920.0 - margin, ry);
                cairo_set_source_rgba(cr, 0.847, 0.835, 0.808, ra);
                cairo_set_line_width(cr, 1.5);
                cairo_stroke(cr);
                cairo_restore(cr);

                char num_str[16];
                snprintf(num_str, sizeof(num_str), "%02d", r + 1);
                hb_draw_text(cr, num_str, "DejaVu Sans Mono Bold 28", margin, ry + 26.0, 90.0, 0, 0.086, 0.396, 0.204, ra, 1.0);
                hb_draw_text(cr, hbj_str(rw, "title", ""), "Inter Display Bold 26", margin + 100.0, ry + 26.0, 520.0, 0, 0.078, 0.078, 0.075, ra, 1.15);
                double dh = hb_draw_text(cr, hbj_str(rw, "body", ""), "Plus Jakarta Sans 21", margin + 650.0, ry + 26.0, stage_w - 650.0, 0, 0.24, 0.24, 0.22, ra, 1.32);
                ry += fmax(120.0, dh + 58.0);
            }
        }

    } else {
        // Default: "editorial_split_50_50"
        hb_draw_spot_illustration(cr, hbj_str(scene, "image_path", ""), margin, stage_y + 30.0, 810.0, 608.0, scene_t, alpha);
        double rx = margin + 868.0;
        double rw = stage_w - 868.0;
        const char *kicker = hbj_str(scene, "kicker", "KEY CONCEPT");
        const char *hl = hbj_str(scene, "headline", "");
        const char *body = hbj_str(scene, "body", "");
        const char *callout = hbj_str(scene, "callout", "");

        hb_draw_text(cr, kicker, "DejaVu Sans Mono Bold 13", rx, stage_y + 36.0, rw, 0, 0.086, 0.396, 0.204, alpha, 1.0);
        double hh = hb_draw_text(cr, hl, "Georgia Bold 42", rx, stage_y + 68.0, rw, 0, 0.078, 0.078, 0.075, alpha, 1.15);
        double bh = hb_draw_text(cr, body, "Plus Jakarta Sans 24", rx, stage_y + 94.0 + hh, rw, 0, 0.20, 0.20, 0.19, alpha, 1.38);

        if (callout[0]) {
            double cy = stage_y + 132.0 + hh + bh;
            cairo_save(cr);
            cairo_set_source_rgba(cr, 0.898, 0.918, 0.902, alpha);
            cairo_rectangle(cr, rx, cy, rw, 108.0);
            cairo_fill(cr);
            cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, alpha);
            cairo_rectangle(cr, rx, cy, 4.0, 108.0);
            cairo_fill(cr);
            cairo_restore(cr);
            hb_draw_text(cr, callout, "Plus Jakarta Sans Medium 19", rx + 24.0, cy + 22.0, rw - 44.0, 0, 0.08, 0.20, 0.12, alpha, 1.32);
        }
    }

    // 4. Persistent Bottom Footer Bar (y: 984..1080px) + Live 16-Bar FFT Waveform
    cairo_save(cr);
    cairo_move_to(cr, 0, 984.0);
    cairo_line_to(cr, 1920.0, 984.0);
    cairo_set_source_rgba(cr, 0.847, 0.835, 0.808, alpha);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);
    cairo_restore(cr);

    const char *footer_url = hbj_str(brand, "footer_url", "academy.hema.studio");
    const char *pres = hbj_str(scene, "presenter", hbj_str(brand, "presenter", "Amara"));
    char pres_str[128];
    snprintf(pres_str, sizeof(pres_str), "PRESENTER: %s", pres);

    hb_draw_text(cr, footer_url, "DejaVu Sans Mono Bold 14", margin, 1018.0, 420.0, 0, 0.28, 0.28, 0.26, alpha, 1.0);
    hb_draw_text(cr, pres_str, "DejaVu Sans Mono Bold 14", 660.0, 1018.0, 600.0, 1, 0.078, 0.078, 0.075, alpha, 1.0);

    // Live 16-bar FFT audio-reactive waveform in #166534 + MM:SS / MM:SS timestamp
    double wf_x = 1920.0 - margin - 280.0;
    double wf_base_y = 1044.0;
    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, alpha);
    for (int b = 0; b < 16; b++) {
        float mag = fft24 ? fft24[(b * 24) / 16] : 0.15f;
        double bh = 4.0 + 34.0 * (double)mag;
        hb_rounded_rect(cr, wf_x + b * 8.0, wf_base_y - bh, 5.0, bh, 2.5);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    int cur_m = (int)t_s / 60, cur_s = (int)t_s % 60;
    int tot_m = (int)total_dur / 60, tot_s = (int)total_dur % 60;
    char ts_str[48];
    snprintf(ts_str, sizeof(ts_str), "%02d:%02d / %02d:%02d", cur_m, cur_s, tot_m, tot_s);
    hb_draw_text(cr, ts_str, "DejaVu Sans Mono Bold 14", wf_x + 144.0, 1018.0, 150.0, 2, 0.28, 0.28, 0.26, alpha, 1.0);

    // 5. Persistent Bottom Progress Line (y: 1074..1080px, 6px height)
    double prog = hb_clamp(t_s / (total_dur > 0.01 ? total_dur : 1.0), 0.0, 1.0);
    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, alpha);
    cairo_rectangle(cr, 0, 1074.0, 1920.0 * prog, 6.0);
    cairo_fill(cr);
    cairo_restore(cr);
}

// -----------------------------------------------------------------------------
// G. PRESET 5: STATION IDENTS & PROMOS (Dark Obsidian Africa Arcs + Kinetic Glass)
// -----------------------------------------------------------------------------
static void hb_draw_ident_map_dark(cairo_t *cr, const HbjVal *brand, const HbjVal *scene, double scene_t, double alpha) {
    // Deep Obsidian studio backdrop with subtle radial spotlight
    cairo_save(cr);
    cairo_pattern_t *pat = cairo_pattern_create_radial(960.0, 520.0, 60.0, 960.0, 520.0, 980.0);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.07, 0.12, 0.10, alpha);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.047, 0.055, 0.071, alpha);
    cairo_set_source(cr, pat);
    cairo_rectangle(cr, 0, 0, 1920, 1080);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);
    cairo_restore(cr);

    // Draw Africa vector map centered with glowing #D99B26 flight arcs
    hb_draw_africa_map(cr, hbj_get(scene, "map"), 160.0, 130.0, 740.0, 820.0, scene_t, alpha);

    // Right-side kinetic Apple Liquid Glass promo card
    double enter = hb_ease_out_cubic(hb_clamp((scene_t - 0.15) / 0.5, 0.0, 1.0));
    double cx = 960.0 + (1.0 - enter) * 32.0;
    double cy = 285.0;
    double cw = 840.0, ch = 485.0;
    hb_draw_liquid_glass(cr, cx, cy, cw, ch, 24.0, 0, alpha * enter);

    const char *kicker = hbj_str(scene, "kicker", "HEMA BROADCAST NETWORK");
    const char *hl = hbj_str(scene, "headline", "");
    const char *sub = hbj_str(scene, "subhead", "");
    const char *url = hbj_str(scene, "url", "hema.studio");
    hb_draw_text(cr, kicker, "DejaVu Sans Mono Bold 14", cx + 44.0, cy + 44.0, cw - 88.0, 0, 0.655, 0.953, 0.816, alpha * enter, 1.0);
    double hh = hb_draw_text(cr, hl, "Inter Display Bold 48", cx + 44.0, cy + 82.0, cw - 88.0, 0, 1.0, 1.0, 1.0, alpha * enter, 1.08);
    double sh = hb_draw_text(cr, sub, "Plus Jakarta Sans 21", cx + 44.0, cy + 104.0 + hh, cw - 88.0, 0, 0.85, 0.88, 0.91, alpha * enter, 1.3);
    hb_draw_text(cr, url, "DejaVu Sans Mono Bold 18", cx + 44.0, cy + 136.0 + hh + sh, cw - 88.0, 0, 0.851, 0.608, 0.149, alpha * enter, 1.0);

    hb_draw_top_hud(cr, brand, hbj_str(scene, "masthead_tag", "IDENT"), hbj_str(scene, "location_pill", ""), alpha);
}

// -----------------------------------------------------------------------------
// H. PRESET 6: HEMA MUSIC VIDEOS (5-Zone Real-Time Lyrics + Mirrored FFT Bars)
// -----------------------------------------------------------------------------
static void hb_draw_music_video_overlay(cairo_t *cr, const HbjVal *brand, const HbjVal *lyrics,
                                        double t_s, double total_dur, const float *fft24, double alpha) {
    double margin = hbj_num(brand, "safe_margin_px", 108.0);

    // 1. Minimal translucent top-left brand badge (HEMA crest + HEMA only)
    hb_draw_emblem(cr, hbj_str(brand, "logo_path", ""), margin + 18.0, 74.0, 34.0, 0.88 * alpha);
    hb_draw_text(cr, hbj_str(brand, "short_name", "HEMA"), "Inter Bold 16", margin + 44.0, 64.0, 160.0, 0, 1.0, 1.0, 1.0, 0.88 * alpha, 1.0);

    // 2. Single-Line Real-Time Lyrics across 5 curated zones
    if (lyrics && lyrics->type == HBJ_ARR) {
        for (int i = 0; i < lyrics->count; i++) {
            HbjVal *ly = lyrics->items[i];
            double l0 = hbj_num(ly, "start_sec", 0.0);
            double l1 = hbj_num(ly, "end_sec", 0.0);
            if (t_s < l0 || t_s >= l1) continue;
            double lt = t_s - l0;
            double ld = l1 - l0;
            double fade_in = hb_ease_out_cubic(hb_clamp(lt / 0.30, 0.0, 1.0));
            double fade_out = hb_clamp((ld - lt) / 0.25, 0.0, 1.0);
            double la = alpha * fade_in * fade_out;
            double glide_y = (1.0 - fade_in) * 12.0;

            const char *txt = hbj_str(ly, "text", "");
            const char *sub = hbj_str(ly, "subtitle", "");
            const char *zone = hbj_str(ly, "zone", "bottom-center");

            double lx = margin, ly_y = 790.0, lw = 1920.0 - 2.0 * margin;
            int align = 1; // center
            if (strcmp(zone, "lower-left") == 0) { lx = margin; ly_y = 720.0; lw = 1120.0; align = 0; }
            else if (strcmp(zone, "lower-right") == 0) { lx = 692.0; ly_y = 720.0; lw = 1120.0; align = 2; }
            else if (strcmp(zone, "upper-right") == 0) { lx = 740.0; ly_y = 148.0; lw = 1072.0; align = 2; }
            else if (strcmp(zone, "center-stage") == 0) { lx = margin; ly_y = 468.0; lw = 1920.0 - 2.0 * margin; align = 1; }

            // Soft dark legibility shadow + crisp white serif lyric line
            hb_draw_text(cr, txt, "Georgia Italic 58", lx + 2.0, ly_y + glide_y + 3.0, lw, align, 0.0, 0.0, 0.0, 0.65 * la, 1.15);
            double th = hb_draw_text(cr, txt, "Georgia Italic 58", lx, ly_y + glide_y, lw, align, 1.0, 1.0, 1.0, la, 1.15);
            if (sub[0]) {
                hb_draw_text(cr, sub, "Plus Jakarta Sans Medium 22", lx + 1.0, ly_y + glide_y + th + 13.0, lw, align, 0.0, 0.0, 0.0, 0.55 * la, 1.2);
                hb_draw_text(cr, sub, "Plus Jakarta Sans Medium 22", lx, ly_y + glide_y + th + 12.0, lw, align, 0.655, 0.953, 0.816, 0.92 * la, 1.2);
            }
            break;
        }
    }

    // 3. Mirrored Bottom-Left & Bottom-Right Audio-Reactive FFT Equalizer Bars
    double base_y = 1044.0;
    cairo_save(cr);
    for (int b = 0; b < 16; b++) {
        float mag = fft24 ? fft24[(b * 24) / 16] : 0.15f;
        double bh = 5.0 + 68.0 * (double)mag;
        // Left side (outer-to-inner)
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, (0.55 + 0.40 * mag) * alpha);
        hb_rounded_rect(cr, margin + b * 11.0, base_y - bh, 6.0, bh, 3.0);
        cairo_fill(cr);
        // Mirrored right side
        cairo_set_source_rgba(cr, 0.655, 0.953, 0.816, (0.55 + 0.40 * mag) * alpha);
        hb_rounded_rect(cr, 1920.0 - margin - (b + 1) * 11.0 + 5.0, base_y - bh, 6.0, bh, 3.0);
        cairo_fill(cr);
    }
    // 4. Slim 3px bottom progress line
    double prog = hb_clamp(t_s / (total_dur > 0.01 ? total_dur : 1.0), 0.0, 1.0);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.25 * alpha);
    cairo_rectangle(cr, 0, 1077.0, 1920.0, 3.0);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 0.655, 0.953, 0.816, 0.95 * alpha);
    cairo_rectangle(cr, 0, 1077.0, 1920.0 * prog, 3.0);
    cairo_fill(cr);
    cairo_restore(cr);
}

// -----------------------------------------------------------------------------
// I. HEMA v3.3.0 BROADCAST TRANSITION LIBRARY (10 Native Cairo Transitions)
//    crossfade, dip_to_black, dip_to_white, slide_left, slide_right,
//    slide_up, wipe_left, wipe_diagonal, iris_zoom, luma_curtain
// -----------------------------------------------------------------------------
static void hb_composite_transition(cairo_t *cr, cairo_surface_t *prev_s, cairo_surface_t *curr_s,
                                    const char *name, double raw_t, int w, int h) {
    double t = hb_clamp(raw_t, 0.0, 1.0);
    double e = hb_ease_in_out(t);
    double ec = hb_ease_out_cubic(t);

    if (!name || !name[0] || strcmp(name, "crossfade") == 0) {
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint_with_alpha(cr, e);
    } else if (strcmp(name, "dip_to_black") == 0) {
        cairo_set_source_rgb(cr, 0.047, 0.055, 0.071);
        cairo_paint(cr);
        if (t < 0.5) {
            cairo_set_source_surface(cr, prev_s, 0, 0);
            cairo_paint_with_alpha(cr, 1.0 - hb_ease_in_out(t * 2.0));
        } else {
            cairo_set_source_surface(cr, curr_s, 0, 0);
            cairo_paint_with_alpha(cr, hb_ease_in_out((t - 0.5) * 2.0));
        }
    } else if (strcmp(name, "dip_to_white") == 0) {
        cairo_set_source_rgb(cr, 0.961, 0.957, 0.941);
        cairo_paint(cr);
        if (t < 0.5) {
            cairo_set_source_surface(cr, prev_s, 0, 0);
            cairo_paint_with_alpha(cr, 1.0 - hb_ease_in_out(t * 2.0));
        } else {
            cairo_set_source_surface(cr, curr_s, 0, 0);
            cairo_paint_with_alpha(cr, hb_ease_in_out((t - 0.5) * 2.0));
        }
    } else if (strcmp(name, "slide_left") == 0) {
        double dx = (double)w * ec;
        cairo_save(cr);
        cairo_translate(cr, -dx, 0);
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        cairo_save(cr);
        cairo_translate(cr, (double)w - dx, 0);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
    } else if (strcmp(name, "slide_right") == 0) {
        double dx = (double)w * ec;
        cairo_save(cr);
        cairo_translate(cr, dx, 0);
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        cairo_save(cr);
        cairo_translate(cr, -(double)w + dx, 0);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
    } else if (strcmp(name, "slide_up") == 0) {
        double dy = (double)h * ec;
        cairo_save(cr);
        cairo_translate(cr, 0, -dy);
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        cairo_save(cr);
        cairo_translate(cr, 0, (double)h - dy);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
    } else if (strcmp(name, "wipe_left") == 0) {
        double wx = (double)w * (1.0 - ec);
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_save(cr);
        cairo_rectangle(cr, wx, 0, (double)w - wx, (double)h);
        cairo_clip(cr);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        // Subtle 4px HEMA Green leading edge bar
        cairo_save(cr);
        cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, 0.9 * (1.0 - fabs(t - 0.5) * 1.6));
        cairo_rectangle(cr, wx - 2.0, 0, 4.0, (double)h);
        cairo_fill(cr);
        cairo_restore(cr);
    } else if (strcmp(name, "wipe_diagonal") == 0) {
        double slant = 320.0;
        double x_edge = ((double)w + slant) * (1.0 - ec);
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_save(cr);
        cairo_move_to(cr, x_edge, 0);
        cairo_line_to(cr, (double)w + slant, 0);
        cairo_line_to(cr, (double)w + slant, (double)h);
        cairo_line_to(cr, x_edge - slant, (double)h);
        cairo_close_path(cr);
        cairo_clip(cr);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        // Sleek gold + green diagonal broadcast leading accent
        cairo_save(cr);
        cairo_move_to(cr, x_edge, 0);
        cairo_line_to(cr, x_edge - slant, (double)h);
        cairo_set_source_rgba(cr, 0.851, 0.608, 0.149, 0.95);
        cairo_set_line_width(cr, 5.0);
        cairo_stroke(cr);
        cairo_restore(cr);
    } else if (strcmp(name, "iris_zoom") == 0) {
        double s_prev = 1.0 + 0.055 * e;
        double s_curr = 1.045 - 0.045 * e;
        cairo_save(cr);
        cairo_translate(cr, w * 0.5, h * 0.5);
        cairo_scale(cr, s_prev, s_prev);
        cairo_translate(cr, -w * 0.5, -h * 0.5);
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        cairo_save(cr);
        cairo_translate(cr, w * 0.5, h * 0.5);
        cairo_scale(cr, s_curr, s_curr);
        cairo_translate(cr, -w * 0.5, -h * 0.5);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint_with_alpha(cr, e);
        cairo_restore(cr);
    } else if (strcmp(name, "luma_curtain") == 0) {
        double half_open = ((double)w * 0.5) * ec;
        double cx = (double)w * 0.5;
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_save(cr);
        cairo_rectangle(cr, cx - half_open, 0, half_open * 2.0, (double)h);
        cairo_clip(cr);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
        // Crisp 2px HEMA Green parting hairlines
        cairo_save(cr);
        cairo_set_source_rgba(cr, 0.086, 0.396, 0.204, 0.85 * (1.0 - t));
        cairo_rectangle(cr, cx - half_open - 1.0, 0, 2.0, (double)h);
        cairo_rectangle(cr, cx + half_open - 1.0, 0, 2.0, (double)h);
        cairo_fill(cr);
        cairo_restore(cr);
    } else {
        cairo_set_source_surface(cr, prev_s, 0, 0);
        cairo_paint(cr);
        cairo_set_source_surface(cr, curr_s, 0, 0);
        cairo_paint_with_alpha(cr, e);
    }
}
