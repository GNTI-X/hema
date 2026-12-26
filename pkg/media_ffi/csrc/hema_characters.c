// =============================================================================
// HEMA v2.2.0 STUDIO VECTOR CHARACTER RIG ENGINE (Pure C99 + Cairo Bezier Art)
// Zero static wobbling JPEGs. Crisp infinite-resolution articulated characters
// with 2-bone IK limbs, hands/fingers, tailored clothing, sculpted hair/beards,
// expressive eyes/eyebrows, 6-shape phoneme lip-sync, and 7 animated actions.
// =============================================================================
#include <math.h>
#include <string.h>

typedef struct {
    // Skin & outline
    double skin_r, skin_g, skin_b;
    double skin_sh_r, skin_sh_g, skin_sh_b;
    // Hair & beard
    double hair_r, hair_g, hair_b;
    int hair_style;   // 0=short_neat, 1=ponytail, 2=bob, 3=tousled, 4=bald_clean
    int has_beard;    // 0=none, 1=full_sculpted_beard
    int has_glasses;  // 0=none, 1=round_frames, 2=rect_frames
    // Outfit
    double top_r, top_g, top_b;
    double top_sh_r, top_sh_g, top_sh_b;
    double inner_r, inner_g, inner_b;
    double pants_r, pants_g, pants_b;
    double shoe_r, shoe_g, shoe_b;
    int outfit_style; // 0=collared_shirt, 1=lab_coat, 2=blazer, 3=hoodie, 4=vest_shirt
    int is_stickman;  // 0=full_vector_character, 1=expressive_studio_stickman
} HemaCharStyle;

static HemaCharStyle hema_get_char_style(int preset_id) {
    HemaCharStyle s;
    memset(&s, 0, sizeof(s));
    switch (preset_id) {
        case 0: // bearded_man (warm cobalt shirt, full sculpted beard, glasses)
            s.skin_r=0.96; s.skin_g=0.80; s.skin_b=0.68;
            s.skin_sh_r=0.86; s.skin_sh_g=0.67; s.skin_sh_b=0.54;
            s.hair_r=0.26; s.hair_g=0.17; s.hair_b=0.11;
            s.hair_style=0; s.has_beard=1; s.has_glasses=1;
            s.top_r=0.16; s.top_g=0.42; s.top_b=0.84;
            s.top_sh_r=0.11; s.top_sh_g=0.31; s.top_sh_b=0.66;
            s.inner_r=0.95; s.inner_g=0.97; s.inner_b=1.0;
            s.pants_r=0.18; s.pants_g=0.22; s.pants_b=0.29;
            s.shoe_r=0.14; s.shoe_g=0.16; s.shoe_b=0.20;
            s.outfit_style=0; s.is_stickman=0;
            break;
        case 1: // woman_scientist (crisp white lab coat, emerald top, ponytail, glasses)
            s.skin_r=0.93; s.skin_g=0.75; s.skin_b=0.62;
            s.skin_sh_r=0.82; s.skin_sh_g=0.62; s.skin_sh_b=0.49;
            s.hair_r=0.18; s.hair_g=0.12; s.hair_b=0.10;
            s.hair_style=1; s.has_beard=0; s.has_glasses=2;
            s.top_r=0.97; s.top_g=0.98; s.top_b=0.99;
            s.top_sh_r=0.84; s.top_sh_g=0.88; s.top_sh_b=0.92;
            s.inner_r=0.06; s.inner_g=0.64; s.inner_b=0.46;
            s.pants_r=0.17; s.pants_g=0.23; s.pants_b=0.31;
            s.shoe_r=0.15; s.shoe_g=0.18; s.shoe_b=0.24;
            s.outfit_style=1; s.is_stickman=0;
            break;
        case 2: // business_woman (tailored crimson blazer, sleek bob)
            s.skin_r=0.97; s.skin_g=0.82; s.skin_b=0.71;
            s.skin_sh_r=0.87; s.skin_sh_g=0.69; s.skin_sh_b=0.58;
            s.hair_r=0.28; s.hair_g=0.18; s.hair_b=0.12;
            s.hair_style=2; s.has_beard=0; s.has_glasses=0;
            s.top_r=0.82; s.top_g=0.16; s.top_b=0.24;
            s.top_sh_r=0.64; s.top_sh_g=0.10; s.top_sh_b=0.17;
            s.inner_r=0.16; s.inner_g=0.19; s.inner_b=0.25;
            s.pants_r=0.14; s.pants_g=0.17; s.pants_b=0.23;
            s.shoe_r=0.10; s.shoe_g=0.12; s.shoe_b=0.16;
            s.outfit_style=2; s.is_stickman=0;
            break;
        case 3: // student_youth (amber hoodie, tousled hair, sneakers)
            s.skin_r=0.78; s.skin_g=0.55; s.skin_b=0.40;
            s.skin_sh_r=0.66; s.skin_sh_g=0.44; s.skin_sh_b=0.31;
            s.hair_r=0.12; s.hair_g=0.10; s.hair_b=0.10;
            s.hair_style=3; s.has_beard=0; s.has_glasses=0;
            s.top_r=0.95; s.top_g=0.66; s.top_b=0.12;
            s.top_sh_r=0.80; s.top_sh_g=0.51; s.top_sh_b=0.06;
            s.inner_r=0.98; s.inner_g=0.98; s.inner_b=0.99;
            s.pants_r=0.22; s.pants_g=0.38; s.pants_b=0.58;
            s.shoe_r=0.94; s.shoe_g=0.95; s.shoe_b=0.97;
            s.outfit_style=3; s.is_stickman=0;
            break;
        case 4: // engineer_builder (indigo sweater vest over white collared shirt, round glasses)
            s.skin_r=0.95; s.skin_g=0.80; s.skin_b=0.67;
            s.skin_sh_r=0.85; s.skin_sh_g=0.67; s.skin_sh_b=0.54;
            s.hair_r=0.16; s.hair_g=0.13; s.hair_b=0.12;
            s.hair_style=0; s.has_beard=0; s.has_glasses=1;
            s.top_r=0.24; s.top_g=0.34; s.top_b=0.76;
            s.top_sh_r=0.17; s.top_sh_g=0.24; s.top_sh_b=0.58;
            s.inner_r=0.98; s.inner_g=0.99; s.inner_b=1.0;
            s.pants_r=0.21; s.pants_g=0.25; s.pants_b=0.32;
            s.shoe_r=0.92; s.shoe_g=0.94; s.shoe_b=0.96;
            s.outfit_style=4; s.is_stickman=0;
            break;
        case 5: // stick_beard (expressive studio stickman with sculpted beard, glasses & warm scarf)
            s.skin_r=0.99; s.skin_g=0.99; s.skin_b=1.0;
            s.hair_r=0.24; s.hair_g=0.16; s.hair_b=0.10;
            s.has_beard=1; s.has_glasses=1;
            s.top_r=0.92; s.top_g=0.45; s.top_b=0.08;
            s.shoe_r=0.10; s.shoe_g=0.14; s.shoe_b=0.22;
            s.is_stickman=1;
            break;
        default: // 6: stickman (sleek Kurzgesagt / Alan Becker expressive minimalist stickman)
            s.skin_r=0.99; s.skin_g=0.99; s.skin_b=1.0;
            s.hair_r=0.10; s.hair_g=0.14; s.hair_b=0.22;
            s.has_beard=0; s.has_glasses=0;
            s.top_r=0.06; s.top_g=0.65; s.top_b=0.48;
            s.shoe_r=0.10; s.shoe_g=0.14; s.shoe_b=0.22;
            s.is_stickman=1;
            break;
    }
    return s;
}

// Helper: draw a tapered capsule limb (upper/lower arm or leg) with crisp outline!
static void hc_capsule(cairo_t *cr, double x0, double y0, double x1, double y1,
                       double w0, double w1, double r, double g, double b, double a, double ink_w) {
    double dx = x1 - x0, dy = y1 - y0;
    double len = sqrt(dx * dx + dy * dy);
    if (len < 0.5) return;
    double nx = -dy / len, ny = dx / len;
    double ang = atan2(dy, dx);

    cairo_save(cr);
    cairo_new_path(cr);
    cairo_arc(cr, x0, y0, w0 * 0.5, ang + 1.5707963, ang + 4.7123889);
    cairo_arc(cr, x1, y1, w1 * 0.5, ang - 1.5707963, ang + 1.5707963);
    cairo_close_path(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_fill_preserve(cr);
    if (ink_w > 0.1) {
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.94 * a);
        cairo_set_line_width(cr, ink_w);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_stroke(cr);
    } else {
        cairo_new_path(cr);
    }
    cairo_restore(cr);
}

// Helper: draw anatomically mirrored hand (side: -1=left, +1=right; thumb always inward/upward!)
static void hc_hand(cairo_t *cr, double hx, double hy, double forearm_ang, double side, double sc, int pointing,
                    double sr, double sg, double sb, double a) {
    cairo_save(cr);
    cairo_translate(cr, hx, hy);
    // forearm_ang: 0 = straight down (+y), +PI/2 = right (+x), -PI/2 = left (-x)
    double rot = 1.5707963 - forearm_ang;
    cairo_rotate(cr, rot);
    if (side < 0.0) cairo_scale(cr, 1.0, -1.0);

    double ink_w = 2.4 * sc;
    // Soft rounded palm
    cairo_save(cr);
    cairo_scale(cr, 1.08, 0.86);
    cairo_arc(cr, 3.0 * sc, 0, 9.2 * sc, 0, 6.2831853);
    cairo_set_source_rgba(cr, sr, sg, sb, a);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.92 * a);
    cairo_set_line_width(cr, ink_w);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Anatomical thumb
    cairo_new_path(cr);
    cairo_move_to(cr, 1.0 * sc, -6.2 * sc);
    cairo_curve_to(cr, 6.5 * sc, -13.8 * sc, 12.5 * sc, -11.5 * sc, 9.5 * sc, -4.2 * sc);
    cairo_set_source_rgba(cr, sr, sg, sb, a);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.92 * a);
    cairo_set_line_width(cr, ink_w * 0.9);
    cairo_stroke(cr);

    if (pointing) {
        cairo_move_to(cr, 8.0 * sc, -2.2 * sc);
        cairo_line_to(cr, 21.5 * sc, -2.5 * sc);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.94 * a);
        cairo_set_line_width(cr, 7.8 * sc);
        cairo_stroke_preserve(cr);
        cairo_set_source_rgba(cr, sr, sg, sb, a);
        cairo_set_line_width(cr, 4.2 * sc);
        cairo_stroke(cr);
    } else {
        cairo_move_to(cr, 8.0 * sc, -2.5 * sc);
        cairo_line_to(cr, 14.0 * sc, -3.0 * sc);
        cairo_move_to(cr, 8.5 * sc, 1.5 * sc);
        cairo_line_to(cr, 14.5 * sc, 2.0 * sc);
        cairo_move_to(cr, 7.0 * sc, 5.2 * sc);
        cairo_line_to(cr, 12.5 * sc, 5.8 * sc);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.76 * a);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_width(cr, 1.8 * sc);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}

// Smooth continuous organic 2-segment FK limb (zero broken-joint kinks or bowties!)
static void hc_draw_smooth_limb(cairo_t *cr,
                                double x0, double y0, double x1, double y1, double x2, double y2,
                                double w, double r1, double g1, double b1,
                                double r2, double g2, double b2,
                                double a, double ink_w) {
    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    // 1. Crisp continuous ink outline behind the whole limb
    if (ink_w > 0.1) {
        cairo_new_path(cr);
        cairo_move_to(cr, x0, y0);
        cairo_line_to(cr, x1, y1);
        cairo_line_to(cr, x2, y2);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.94 * a);
        cairo_set_line_width(cr, w + ink_w * 2.0);
        cairo_stroke(cr);
    }

    // 2. Lower segment (forearm / shin)
    cairo_new_path(cr);
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_set_source_rgba(cr, r2, g2, b2, a);
    cairo_set_line_width(cr, w * 0.90);
    cairo_stroke(cr);

    // 3. Upper segment (upper arm / thigh) smoothly overlapping joint
    cairo_new_path(cr);
    cairo_move_to(cr, x0, y0);
    cairo_line_to(cr, x1, y1);
    cairo_set_source_rgba(cr, r1, g1, b1, a);
    cairo_set_line_width(cr, w);
    cairo_stroke(cr);

    cairo_restore(cr);
}

// Helper: draw shoe with sole & toe cap
static void hc_shoe(cairo_t *cr, double fx, double fy, double facing, double sc,
                    double r, double g, double b, double a) {
    cairo_save(cr);
    cairo_translate(cr, fx, fy);
    cairo_scale(cr, facing, 1.0);
    cairo_new_path(cr);
    cairo_move_to(cr, -12.0 * sc, -5.0 * sc);
    cairo_line_to(cr, 10.0 * sc, -5.0 * sc);
    cairo_curve_to(cr, 24.0 * sc, -4.0 * sc, 28.0 * sc, 5.0 * sc, 25.0 * sc, 11.0 * sc);
    cairo_line_to(cr, -14.0 * sc, 11.0 * sc);
    cairo_curve_to(cr, -17.0 * sc, 6.0 * sc, -16.0 * sc, -2.0 * sc, -12.0 * sc, -5.0 * sc);
    cairo_close_path(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.94 * a);
    cairo_set_line_width(cr, 2.8 * sc);
    cairo_stroke(cr);
    // Crisp white sole stripe
    cairo_move_to(cr, -12.0 * sc, 9.0 * sc);
    cairo_line_to(cr, 23.0 * sc, 9.0 * sc);
    cairo_set_source_rgba(cr, 0.92, 0.94, 0.97, 0.85 * a);
    cairo_set_line_width(cr, 2.4 * sc);
    cairo_stroke(cr);
    cairo_restore(cr);
}

// Analytic 2-bone IK solver for knee/elbow joint!
static void hc_solve_2bone_ik(double ax, double ay, double tx, double ty,
                              double l1, double l2, double bend_dir,
                              double *jx, double *jy) {
    double dx = tx - ax, dy = ty - ay;
    double d = sqrt(dx * dx + dy * dy);
    if (d < 1.0) d = 1.0;
    double max_d = (l1 + l2) * 0.992;
    if (d > max_d) { dx *= max_d / d; dy *= max_d / d; d = max_d; }
    double cos_a = (l1 * l1 + d * d - l2 * l2) / (2.0 * l1 * d);
    if (cos_a < -1.0) cos_a = -1.0;
    if (cos_a > 1.0) cos_a = 1.0;
    double base_ang = atan2(dy, dx);
    double off_ang = acos(cos_a) * bend_dir;
    *jx = ax + cos(base_ang + off_ang) * l1;
    *jy = ay + sin(base_ang + off_ang) * l1;
}

// Expressive Face with Blinking Eyes, Catchlights, Eyebrows, Sculpted Beard & 6-Shape Phoneme Lip-Sync!
static void hc_draw_face_and_hair(cairo_t *cr, const HemaCharStyle *s,
                                  double hx, double hy, double tilt, double sc,
                                  double t_s, double rms, int action_id, double a) {
    cairo_save(cr);
    cairo_translate(cr, hx, hy);
    cairo_rotate(cr, tilt);

    double ink_w = 3.2 * sc;

    // 1. Back hair (for ponytail or bob)
    if (!s->is_stickman && s->hair_style == 1) {
        // Flowing ponytail behind neck
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, -26.0 * sc, -4.0 * sc);
        cairo_curve_to(cr, -52.0 * sc, 2.0 * sc, -58.0 * sc, 36.0 * sc, -40.0 * sc, 54.0 * sc);
        cairo_curve_to(cr, -28.0 * sc, 40.0 * sc, -30.0 * sc, 18.0 * sc, -20.0 * sc, 10.0 * sc);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, s->hair_r, s->hair_g, s->hair_b, a);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.92 * a);
        cairo_set_line_width(cr, ink_w);
        cairo_stroke(cr);
        cairo_restore(cr);
    } else if (!s->is_stickman && s->hair_style == 2) {
        // Sleek bob behind head
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, -38.0 * sc, -18.0 * sc);
        cairo_curve_to(cr, -48.0 * sc, 10.0 * sc, -44.0 * sc, 36.0 * sc, -26.0 * sc, 42.0 * sc);
        cairo_line_to(cr, 28.0 * sc, 42.0 * sc);
        cairo_curve_to(cr, 44.0 * sc, 34.0 * sc, 46.0 * sc, 8.0 * sc, 38.0 * sc, -18.0 * sc);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, s->hair_r, s->hair_g, s->hair_b, a);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.92 * a);
        cairo_set_line_width(cr, ink_w);
        cairo_stroke(cr);
        cairo_restore(cr);
    }

    // 2. Ears (for illustrated characters)
    if (!s->is_stickman) {
        cairo_arc(cr, -35.0 * sc, 4.0 * sc, 8.5 * sc, 0, 6.2831853);
        cairo_set_source_rgba(cr, s->skin_sh_r, s->skin_sh_g, s->skin_sh_b, a);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.9 * a);
        cairo_set_line_width(cr, 2.4 * sc);
        cairo_stroke(cr);

        cairo_arc(cr, 35.0 * sc, 4.0 * sc, 8.5 * sc, 0, 6.2831853);
        cairo_set_source_rgba(cr, s->skin_sh_r, s->skin_sh_g, s->skin_sh_b, a);
        cairo_fill_preserve(cr);
        cairo_stroke(cr);
    }

    // 3. Shaped Head Silhouette (slightly tapered jaw for natural appeal!)
    cairo_new_path(cr);
    if (s->is_stickman) {
        cairo_arc(cr, 0, 0, 38.0 * sc, 0, 6.2831853);
    } else {
        cairo_move_to(cr, 0, -44.0 * sc);
        cairo_curve_to(cr, 34.0 * sc, -44.0 * sc, 39.0 * sc, -14.0 * sc, 35.0 * sc, 12.0 * sc);
        cairo_curve_to(cr, 32.0 * sc, 34.0 * sc, 16.0 * sc, 45.0 * sc, 0, 45.0 * sc);
        cairo_curve_to(cr, -16.0 * sc, 45.0 * sc, -32.0 * sc, 34.0 * sc, -35.0 * sc, 12.0 * sc);
        cairo_curve_to(cr, -39.0 * sc, -14.0 * sc, -34.0 * sc, -44.0 * sc, 0, -44.0 * sc);
        cairo_close_path(cr);
    }
    cairo_set_source_rgba(cr, s->skin_r, s->skin_g, s->skin_b, a);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.95 * a);
    cairo_set_line_width(cr, ink_w);
    cairo_stroke(cr);

    // Subtle warm cheek blush
    if (!s->is_stickman) {
        cairo_arc(cr, -19.0 * sc, 10.0 * sc, 7.5 * sc, 0, 6.2831853);
        cairo_set_source_rgba(cr, 0.94, 0.45, 0.42, 0.18 * a);
        cairo_fill(cr);
        cairo_arc(cr, 19.0 * sc, 10.0 * sc, 7.5 * sc, 0, 6.2831853);
        cairo_fill(cr);
    }

    // 4. Sculpted Full Beard + Mustache (real jaw-hugging Bezier geometry!)
    if (s->has_beard) {
        double br = s->hair_r, bg = s->hair_g, bb = s->hair_b;
        cairo_new_path(cr);
        cairo_move_to(cr, -34.0 * sc, 4.0 * sc);
        cairo_curve_to(cr, -36.0 * sc, 26.0 * sc, -20.0 * sc, 49.0 * sc, 0.0, 50.0 * sc);
        cairo_curve_to(cr, 20.0 * sc, 49.0 * sc, 36.0 * sc, 26.0 * sc, 34.0 * sc, 4.0 * sc);
        cairo_curve_to(cr, 26.0 * sc, 14.0 * sc, 20.0 * sc, 22.0 * sc, 14.0 * sc, 16.0 * sc);
        cairo_curve_to(cr, 8.0 * sc, 10.0 * sc, -8.0 * sc, 10.0 * sc, -14.0 * sc, 16.0 * sc);
        cairo_curve_to(cr, -20.0 * sc, 22.0 * sc, -26.0 * sc, 14.0 * sc, -34.0 * sc, 4.0 * sc);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, br, bg, bb, 0.96 * a);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.90 * a);
        cairo_set_line_width(cr, 2.4 * sc);
        cairo_stroke(cr);
    }

    // 5. Front Hair Styles (Bezier locks!)
    if (!s->is_stickman) {
        cairo_new_path(cr);
        if (s->hair_style == 0) {
            // Neat modern side-parted hair
            cairo_move_to(cr, -36.0 * sc, -10.0 * sc);
            cairo_curve_to(cr, -40.0 * sc, -44.0 * sc, -14.0 * sc, -58.0 * sc, 14.0 * sc, -52.0 * sc);
            cairo_curve_to(cr, 34.0 * sc, -48.0 * sc, 42.0 * sc, -30.0 * sc, 36.0 * sc, -8.0 * sc);
            cairo_curve_to(cr, 26.0 * sc, -26.0 * sc, 6.0 * sc, -28.0 * sc, -14.0 * sc, -25.0 * sc);
            cairo_curve_to(cr, -25.0 * sc, -23.0 * sc, -30.0 * sc, -16.0 * sc, -36.0 * sc, -10.0 * sc);
        } else if (s->hair_style == 1 || s->hair_style == 2) {
            // Swept bangs
            cairo_move_to(cr, -37.0 * sc, -6.0 * sc);
            cairo_curve_to(cr, -40.0 * sc, -44.0 * sc, -12.0 * sc, -54.0 * sc, 16.0 * sc, -50.0 * sc);
            cairo_curve_to(cr, 36.0 * sc, -46.0 * sc, 42.0 * sc, -24.0 * sc, 37.0 * sc, -4.0 * sc);
            cairo_curve_to(cr, 24.0 * sc, -22.0 * sc, 4.0 * sc, -30.0 * sc, -10.0 * sc, -20.0 * sc);
            cairo_curve_to(cr, -20.0 * sc, -14.0 * sc, -28.0 * sc, -10.0 * sc, -37.0 * sc, -6.0 * sc);
        } else {
            // Energetic tousled student hair
            cairo_move_to(cr, -36.0 * sc, -10.0 * sc);
            cairo_curve_to(cr, -44.0 * sc, -38.0 * sc, -24.0 * sc, -58.0 * sc, -4.0 * sc, -52.0 * sc);
            cairo_line_to(cr, 6.0 * sc, -60.0 * sc);
            cairo_curve_to(cr, 24.0 * sc, -54.0 * sc, 42.0 * sc, -38.0 * sc, 37.0 * sc, -10.0 * sc);
            cairo_curve_to(cr, 24.0 * sc, -24.0 * sc, 6.0 * sc, -24.0 * sc, -12.0 * sc, -24.0 * sc);
            cairo_curve_to(cr, -24.0 * sc, -24.0 * sc, -30.0 * sc, -16.0 * sc, -36.0 * sc, -10.0 * sc);
        }
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, s->hair_r, s->hair_g, s->hair_b, a);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.92 * a);
        cairo_set_line_width(cr, 2.6 * sc);
        cairo_stroke(cr);
    }

    // 6. Expressive Eyes (Sclera + Iris + Catchlight + Natural Blink + Gaze)
    double blink_p = fmod(t_s, 3.3);
    int blinking = (blink_p > 3.16) ? 1 : 0;
    double gaze_x = (action_id == 2) ? 2.5 * sc : ((action_id == 3) ? -2.5 * sc : sin(t_s * 0.7) * 1.4 * sc);
    double gaze_y = (action_id == 5) ? -2.8 * sc : 0.0; // look up when thinking!
    double ex[2] = { -14.0 * sc, 14.0 * sc };
    double ey = -5.0 * sc;
    for (int i = 0; i < 2; i++) {
        if (blinking) {
            cairo_move_to(cr, ex[i] - 6.0 * sc, ey);
            cairo_curve_to(cr, ex[i] - 2.0 * sc, ey + 3.0 * sc, ex[i] + 2.0 * sc, ey + 3.0 * sc, ex[i] + 6.0 * sc, ey);
            cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.95 * a);
            cairo_set_line_width(cr, 2.8 * sc);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_stroke(cr);
        } else {
            if (!s->is_stickman) {
                cairo_arc(cr, ex[i], ey, 6.8 * sc, 0, 6.2831853);
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, a);
                cairo_fill_preserve(cr);
                cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.85 * a);
                cairo_set_line_width(cr, 1.8 * sc);
                cairo_stroke(cr);
            }
            cairo_arc(cr, ex[i] + gaze_x, ey + gaze_y, (s->is_stickman ? 4.4 : 4.1) * sc, 0, 6.2831853);
            cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.98 * a);
            cairo_fill(cr);
            // Crisp eye catchlight!
            cairo_arc(cr, ex[i] + gaze_x - 1.5 * sc, ey + gaze_y - 1.6 * sc, 1.5 * sc, 0, 6.2831853);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95 * a);
            cairo_fill(cr);
        }
        // Expressive Eyebrows (lift with speech_rms or tilt when thinking!)
        double brow_lift = rms * 4.0 * sc + ((action_id == 6) ? 3.5 * sc : 0.0);
        double brow_tilt = (action_id == 5 && i == 1) ? -3.0 * sc : 0.0;
        cairo_move_to(cr, ex[i] - 7.5 * sc, ey - 11.0 * sc - brow_lift);
        cairo_curve_to(cr, ex[i] - 2.0 * sc, ey - 14.5 * sc - brow_lift + brow_tilt,
                           ex[i] + 3.0 * sc, ey - 14.5 * sc - brow_lift,
                           ex[i] + 7.5 * sc, ey - 11.0 * sc - brow_lift - brow_tilt);
        cairo_set_source_rgba(cr, s->hair_r, s->hair_g, s->hair_b, 0.95 * a);
        cairo_set_line_width(cr, 3.0 * sc);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_stroke(cr);
    }

    // 7. Glasses (crisp studio frames)
    if (s->has_glasses) {
        cairo_set_source_rgba(cr, 0.10, 0.13, 0.20, 0.92 * a);
        cairo_set_line_width(cr, 2.6 * sc);
        if (s->has_glasses == 1) {
            cairo_arc(cr, -14.0 * sc, ey, 11.5 * sc, 0, 6.2831853); cairo_stroke(cr);
            cairo_arc(cr,  14.0 * sc, ey, 11.5 * sc, 0, 6.2831853); cairo_stroke(cr);
            cairo_move_to(cr, -2.5 * sc, ey); cairo_line_to(cr, 2.5 * sc, ey); cairo_stroke(cr);
        } else {
            cairo_rectangle(cr, -26.0 * sc, ey - 9.0 * sc, 23.0 * sc, 16.0 * sc); cairo_stroke(cr);
            cairo_rectangle(cr,   3.0 * sc, ey - 9.0 * sc, 23.0 * sc, 16.0 * sc); cairo_stroke(cr);
            cairo_move_to(cr, -3.0 * sc, ey - 1.0 * sc); cairo_line_to(cr, 3.0 * sc, ey - 1.0 * sc); cairo_stroke(cr);
        }
    }

    // Subtle nose curve (for illustrated characters)
    if (!s->is_stickman) {
        cairo_move_to(cr, 1.0 * sc, 1.0 * sc);
        cairo_curve_to(cr, 4.5 * sc, 6.0 * sc, 3.0 * sc, 10.0 * sc, -1.5 * sc, 10.5 * sc);
        cairo_set_source_rgba(cr, s->skin_sh_r * 0.82, s->skin_sh_g * 0.82, s->skin_sh_b * 0.82, 0.85 * a);
        cairo_set_line_width(cr, 2.2 * sc);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_stroke(cr);
    }

    // 8. TRUE 6-SHAPE PHONEME LIP-SYNC MOUTH (Warm smile -> parted -> Eh -> Oh -> Wide Ah!)
    double my = 21.0 * sc;
    if (rms < 0.055) {
        // Warm relaxed smile curve (or thoughtful flat/tilt curve when thinking)
        cairo_move_to(cr, -12.0 * sc, my - 1.0 * sc);
        if (action_id == 5) {
            cairo_curve_to(cr, -4.0 * sc, my + 2.0 * sc, 4.0 * sc, my - 2.0 * sc, 10.0 * sc, my - 1.0 * sc);
        } else {
            cairo_curve_to(cr, -5.0 * sc, my + 8.5 * sc, 5.0 * sc, my + 8.5 * sc, 12.0 * sc, my - 1.0 * sc);
        }
        cairo_set_source_rgba(cr, s->has_beard ? 0.96 : 0.14, s->has_beard ? 0.90 : 0.14, s->has_beard ? 0.88 : 0.20, 0.95 * a);
        cairo_set_line_width(cr, 3.0 * sc);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_stroke(cr);
    } else if (rms < 0.22) {
        // Parted smile with crisp white upper teeth!
        cairo_new_path(cr);
        cairo_move_to(cr, -13.0 * sc, my - 2.0 * sc);
        cairo_curve_to(cr, -5.0 * sc, my - 1.0 * sc, 5.0 * sc, my - 1.0 * sc, 13.0 * sc, my - 2.0 * sc);
        cairo_curve_to(cr, 9.0 * sc, my + 9.0 * sc, -9.0 * sc, my + 9.0 * sc, -13.0 * sc, my - 2.0 * sc);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, a);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.10, 0.12, 0.18, 0.92 * a);
        cairo_set_line_width(cr, 2.2 * sc);
        cairo_stroke(cr);
    } else {
        // Expressive Open Phoneme D-Shape / Oval with Dark Interior, Upper Teeth & Warm Tongue!
        double mw = (rms > 0.45 && rms < 0.65) ? 10.5 * sc : 14.5 * sc; // narrower "Oh" vs wider "Ah"
        double mh = (7.0 + rms * 13.0) * sc;
        if (mh > 17.5 * sc) mh = 17.5 * sc;
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, -mw, my - 3.0 * sc);
        cairo_curve_to(cr, -mw * 0.4, my - 4.5 * sc, mw * 0.4, my - 4.5 * sc, mw, my - 3.0 * sc);
        cairo_curve_to(cr, mw * 0.95, my + mh, -mw * 0.95, my + mh, -mw, my - 3.0 * sc);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.48, 0.12, 0.16, 0.96 * a);
        cairo_fill_preserve(cr);
        cairo_clip(cr);
        // Upper white teeth strip
        cairo_rectangle(cr, -mw, my - 4.5 * sc, mw * 2.0, 4.5 * sc);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, a);
        cairo_fill(cr);
        // Warm pink tongue arc at bottom
        cairo_arc(cr, 0, my + mh + 2.0 * sc, mw * 0.65, 3.14159, 6.2831853);
        cairo_set_source_rgba(cr, 0.90, 0.36, 0.40, 0.92 * a);
        cairo_fill(cr);
        cairo_restore(cr);

        // Crisp mouth outline
        cairo_new_path(cr);
        cairo_move_to(cr, -mw, my - 3.0 * sc);
        cairo_curve_to(cr, -mw * 0.4, my - 4.5 * sc, mw * 0.4, my - 4.5 * sc, mw, my - 3.0 * sc);
        cairo_curve_to(cr, mw * 0.95, my + mh, -mw * 0.95, my + mh, -mw, my - 3.0 * sc);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.10, 0.12, 0.18, 0.94 * a);
        cairo_set_line_width(cr, 2.4 * sc);
        cairo_stroke(cr);
    }

    cairo_restore(cr);
}

// =============================================================================
// PUBLIC ENTRY: hema_draw_studio_character (Anatomical FK Rig + Smooth Organic Limbs)
// preset_id: 0=bearded_man, 1=woman_scientist, 2=business_woman,
//            3=student_youth, 4=engineer_builder, 5=stick_beard, 6=stickman
// action_id: 0=talk, 1=walk, 2=point_right, 3=point_left, 4=wave, 5=think, 6=celebrate
// =============================================================================
int32_t hema_draw_studio_character(
    int32_t surf_handle,
    int32_t preset_id,
    int32_t action_id,
    double cx, double cy,
    double sc,
    double t_s,
    double speech_rms,
    double alpha
) {
    if (alpha <= 0.001) return 0;
    cairo_t *cr = NULL;
    if (hema_internal_get_cairo_ctx(surf_handle, &cr) != 0 || !cr) return -1;

    HemaCharStyle s = hema_get_char_style(preset_id);
    int walking = (action_id == 1) ? 1 : 0;
    double ink_w = 3.0 * sc;

    // Smooth organic motion curves
    double walk_ph = t_s * 7.2;
    double breath = sin(t_s * 2.4) * 2.4 * sc;
    double sway = walking ? sin(walk_ph) * 3.0 * sc : sin(t_s * 1.4) * 3.5 * sc;
    double bounce = walking ? fabs(sin(walk_ph)) * 9.0 * sc : ((action_id == 6) ? fabs(sin(t_s * 5.2)) * 12.0 * sc : 0.0);

    // Skeletal root coordinates
    double hip_x = cx + sway * 0.4;
    double hip_y = cy + 32.0 * sc - bounce;
    double lean = walking ? 7.5 * sc : sway * 0.45;
    double sh_x = hip_x + lean;
    double sh_y = hip_y - 104.0 * sc - breath;
    double head_x = sh_x + lean * 0.22;
    double head_y = sh_y - 54.0 * sc - speech_rms * 3.0 * sc;
    double head_tilt = walking ? sin(walk_ph) * 0.03 : sin(t_s * 1.6) * 0.028 + sin(t_s * 5.8) * speech_rms * 0.035;
    if (action_id == 5) head_tilt = -0.08;

    // 1. Soft studio ground shadow ellipse
    cairo_save(cr);
    cairo_translate(cr, cx, cy + 202.0 * sc);
    cairo_scale(cr, 1.0, 0.22);
    cairo_arc(cr, 0, 0, 62.0 * sc, 0, 6.2831853);
    cairo_set_source_rgba(cr, 0.06, 0.09, 0.16, 0.14 * alpha);
    cairo_fill(cr);
    cairo_restore(cr);

    // 2. Anatomical FK Legs (natural biomechanical walk stride, straight relaxed stance!)
    double l_hip_x = hip_x - (s.is_stickman ? 8.0 : 16.0) * sc;
    double r_hip_x = hip_x + (s.is_stickman ? 8.0 : 16.0) * sc;
    double thigh_l = 78.0 * sc, shin_l = 80.0 * sc;
    double lk_x, lk_y, lf_x, lf_y, rk_x, rk_y, rf_x, rf_y;

    if (walking) {
        // Real biomechanical FK walk: thigh swings smoothly, knee bends ONLY backward on lift phase!
        double l_th_a = sin(walk_ph) * 0.42;
        double l_kn_bend = fmax(0.0, -cos(walk_ph)) * 0.65;
        double l_sh_a = l_th_a - l_kn_bend;
        lk_x = l_hip_x + sin(l_th_a) * thigh_l;
        lk_y = hip_y + cos(l_th_a) * thigh_l;
        lf_x = lk_x + sin(l_sh_a) * shin_l;
        lf_y = lk_y + cos(l_sh_a) * shin_l;

        double r_th_a = sin(walk_ph + 3.14159) * 0.42;
        double r_kn_bend = fmax(0.0, -cos(walk_ph + 3.14159)) * 0.65;
        double r_sh_a = r_th_a - r_kn_bend;
        rk_x = r_hip_x + sin(r_th_a) * thigh_l;
        rk_y = hip_y + cos(r_th_a) * thigh_l;
        rf_x = rk_x + sin(r_sh_a) * shin_l;
        rf_y = rk_y + cos(r_sh_a) * shin_l;
    } else {
        // Natural relaxed standing legs planted cleanly on floor
        lf_x = cx - 22.0 * sc; lf_y = cy + 190.0 * sc;
        rf_x = cx + 22.0 * sc; rf_y = cy + 190.0 * sc;
        lk_x = (l_hip_x + lf_x) * 0.5; lk_y = (hip_y + lf_y) * 0.5;
        rk_x = (r_hip_x + rf_x) * 0.5; rk_y = (hip_y + rf_y) * 0.5;
    }

    double leg_w = s.is_stickman ? 8.5 * sc : 22.0 * sc;
    double pr = s.is_stickman ? 0.08 : s.pants_r;
    double pg = s.is_stickman ? 0.11 : s.pants_g;
    double pb = s.is_stickman ? 0.18 : s.pants_b;

    hc_draw_smooth_limb(cr, l_hip_x, hip_y, lk_x, lk_y, lf_x, lf_y, leg_w, pr*0.9, pg*0.9, pb*0.9, pr*0.9, pg*0.9, pb*0.9, alpha, s.is_stickman ? 0.0 : ink_w);
    hc_shoe(cr, lf_x, lf_y + 4.0 * sc, walking ? 1.0 : -0.95, sc * (s.is_stickman ? 0.72 : 1.0), s.shoe_r, s.shoe_g, s.shoe_b, alpha);

    hc_draw_smooth_limb(cr, r_hip_x, hip_y, rk_x, rk_y, rf_x, rf_y, leg_w, pr, pg, pb, pr, pg, pb, alpha, s.is_stickman ? 0.0 : ink_w);
    hc_shoe(cr, rf_x, rf_y + 4.0 * sc, 1.0, sc * (s.is_stickman ? 0.72 : 1.0), s.shoe_r, s.shoe_g, s.shoe_b, alpha);

    // 3. Anatomical Forward Kinematics (FK) Arms!
    // Angle convention: 0 = straight down (+y), +PI/2 = right (+x), -PI/2 = left (-x), +-PI = straight up (-y)
    double l_sh_x = sh_x - (s.is_stickman ? 7.0 : 30.0) * sc;
    double r_sh_x = sh_x + (s.is_stickman ? 7.0 : 30.0) * sc;
    double arm_y = sh_y + 15.0 * sc;
    double l_uarm = 52.0 * sc, l_farm = 48.0 * sc;
    double r_uarm = 52.0 * sc, r_farm = 48.0 * sc;

    double l_sh_a = -0.16, l_fa_a = -0.28;
    double r_sh_a =  0.16, r_fa_a =  0.28;
    int l_ptr = 0, r_ptr = 0;
    double gest = 0.25 + speech_rms * 0.85;

    if (action_id == 1) { // walk: natural opposite-phase arm pendulum swing!
        l_sh_a = -0.12 - sin(walk_ph) * 0.42;
        l_fa_a = l_sh_a + 0.28 + fmax(0.0, -sin(walk_ph)) * 0.30;
        r_sh_a =  0.12 + sin(walk_ph) * 0.42;
        r_fa_a = r_sh_a + 0.28 + fmax(0.0,  sin(walk_ph)) * 0.30;
    } else if (action_id == 2) { // point_right: relaxed left side, clean natural right arm pointing!
        l_sh_a = -0.16 - sin(t_s * 1.8) * 0.03;
        l_fa_a = -0.04;
        r_sh_a =  1.18 + sin(t_s * 2.8) * 0.04;
        r_fa_a =  1.42 + sin(t_s * 2.8 - 0.3) * 0.05;
        r_ptr = 1;
    } else if (action_id == 3) { // point_left: clean mirror!
        l_sh_a = -1.18 - sin(t_s * 2.8) * 0.04;
        l_fa_a = -1.42 - sin(t_s * 2.8 - 0.3) * 0.05;
        r_sh_a =  0.16 + sin(t_s * 1.8) * 0.03;
        r_fa_a =  0.04;
        l_ptr = 1;
    } else if (action_id == 4) { // wave: natural lifted shoulder + smooth rhythmic forearm wave!
        l_sh_a = -0.16;
        l_fa_a = -0.04;
        r_sh_a =  1.88 + sin(t_s * 3.5) * 0.04;
        r_fa_a =  2.72 + sin(t_s * 7.8) * 0.24;
    } else if (action_id == 5) { // think: left arm folded gently across waist, right elbow tucked down & hand resting gently on chin!
        l_sh_a = -0.08;
        l_fa_a =  1.42; // left forearm rests horizontally across waist supporting right elbow!
        r_uarm = 36.0 * sc; // natural 2.5D foreshortening as upper arm angles slightly forward
        r_farm = 56.0 * sc;
        r_sh_a =  0.22; // elbow stays tucked naturally down by ribcage (NO chicken wing!)
        r_fa_a = -2.62 + sin(t_s * 2.0) * 0.025; // forearm rises cleanly inward to chin!
    } else if (action_id == 6) { // celebrate: smooth joyful open-V arms!
        l_sh_a = -2.28 + sin(t_s * 5.2) * 0.08;
        l_fa_a = -2.68 + sin(t_s * 5.2 - 0.3) * 0.12;
        r_sh_a =  2.28 - sin(t_s * 5.2) * 0.08;
        r_fa_a =  2.68 - sin(t_s * 5.2 - 0.3) * 0.12;
    } else { // 0: natural rhythmic talking & open-palm explaining!
        l_sh_a = -0.26 - sin(t_s * 3.0) * 0.08 * gest;
        l_fa_a = -0.88 - sin(t_s * 3.0 - 0.35) * 0.22 * gest;
        r_sh_a =  0.32 + cos(t_s * 3.4) * 0.10 * gest;
        r_fa_a =  1.05 + cos(t_s * 3.4 - 0.35) * 0.28 * gest;
    }

    double le_x = l_sh_x + sin(l_sh_a) * l_uarm;
    double le_y = arm_y  + cos(l_sh_a) * l_uarm;
    double lh_x = le_x   + sin(l_fa_a) * l_farm;
    double lh_y = le_y   + cos(l_fa_a) * l_farm;

    double re_x = r_sh_x + sin(r_sh_a) * r_uarm;
    double re_y = arm_y  + cos(r_sh_a) * r_uarm;
    double rh_x = re_x   + sin(r_fa_a) * r_farm;
    double rh_y = re_y   + cos(r_fa_a) * r_farm;

    double arm_w = s.is_stickman ? 7.8 * sc : 17.5 * sc;
    double ar_c = s.is_stickman ? 0.08 : s.top_r;
    double ag_c = s.is_stickman ? 0.11 : s.top_g;
    double ab_c = s.is_stickman ? 0.18 : s.top_b;
    double fr_c = s.is_stickman ? 0.08 : ((s.outfit_style == 0 || s.outfit_style == 4) ? s.skin_r : s.top_r);
    double fg_c = s.is_stickman ? 0.11 : ((s.outfit_style == 0 || s.outfit_style == 4) ? s.skin_g : s.top_g);
    double fb_c = s.is_stickman ? 0.18 : ((s.outfit_style == 0 || s.outfit_style == 4) ? s.skin_b : s.top_b);

    // Draw Left Arm (behind torso unless crossing in front during 'think')
    if (action_id != 5) {
        hc_draw_smooth_limb(cr, l_sh_x, arm_y, le_x, le_y, lh_x, lh_y, arm_w, ar_c, ag_c, ab_c, fr_c, fg_c, fb_c, alpha, s.is_stickman ? 0.0 : ink_w);
        hc_hand(cr, lh_x, lh_y, l_fa_a, -1.0, sc * (s.is_stickman ? 0.78 : 1.0), l_ptr, s.skin_r, s.skin_g, s.skin_b, alpha);
    }

    // 4. Tailored Torso / Spine!
    if (s.is_stickman) {
        // Fluid curved Bezier stickman spine + colorful accent scarf/collar
        cairo_save(cr);
        cairo_move_to(cr, hip_x, hip_y);
        cairo_curve_to(cr, hip_x + lean * 0.5, hip_y - 35.0 * sc, sh_x - lean * 0.2, sh_y + 30.0 * sc, sh_x, sh_y);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.96 * alpha);
        cairo_set_line_width(cr, 10.5 * sc);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_stroke(cr);
        // Accent scarf knot + flowing tail
        cairo_arc(cr, sh_x, sh_y + 6.0 * sc, 11.0 * sc, 0, 6.2831853);
        cairo_set_source_rgba(cr, s.top_r, s.top_g, s.top_b, alpha);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.92 * alpha);
        cairo_set_line_width(cr, 2.4 * sc);
        cairo_stroke(cr);
        cairo_restore(cr);
    } else {
        // Neck cylinder
        hc_capsule(cr, sh_x, sh_y + 4.0 * sc, head_x, head_y + 28.0 * sc, 20.0 * sc, 18.0 * sc, s.skin_sh_r, s.skin_sh_g, s.skin_sh_b, alpha, 2.4 * sc);

        // Tapered Torso Silhouette (shoulders wider than waist, tailored jacket/coat/hoodie!)
        double coat_drop = (s.outfit_style == 1) ? 42.0 * sc : ((s.outfit_style == 2) ? 18.0 * sc : 6.0 * sc);
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, sh_x - 38.0 * sc, sh_y + 6.0 * sc);
        cairo_curve_to(cr, sh_x - 36.0 * sc, sh_y - 6.0 * sc, sh_x + 36.0 * sc, sh_y - 6.0 * sc, sh_x + 38.0 * sc, sh_y + 6.0 * sc);
        cairo_line_to(cr, hip_x + 34.0 * sc, hip_y + coat_drop);
        cairo_curve_to(cr, hip_x + 14.0 * sc, hip_y + coat_drop + 8.0 * sc, hip_x - 14.0 * sc, hip_y + coat_drop + 8.0 * sc, hip_x - 34.0 * sc, hip_y + coat_drop);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, s.top_r, s.top_g, s.top_b, alpha);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.94 * alpha);
        cairo_set_line_width(cr, ink_w);
        cairo_stroke(cr);

        // Outfit-specific tailoring details (lapels, V-neck inner shirt, hoodie strings, pocket!)
        if (s.outfit_style == 1 || s.outfit_style == 2) {
            // Lab coat or Blazer inner V-shirt + crisp lapels
            cairo_new_path(cr);
            cairo_move_to(cr, sh_x - 15.0 * sc, sh_y + 2.0 * sc);
            cairo_line_to(cr, sh_x + 15.0 * sc, sh_y + 2.0 * sc);
            cairo_line_to(cr, hip_x + 10.0 * sc, hip_y + 4.0 * sc);
            cairo_line_to(cr, hip_x - 10.0 * sc, hip_y + 4.0 * sc);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, s.inner_r, s.inner_g, s.inner_b, alpha);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.9 * alpha);
            cairo_set_line_width(cr, 2.2 * sc);
            cairo_stroke(cr);
            // Pocket & pen on lab coat
            if (s.outfit_style == 1) {
                cairo_rectangle(cr, sh_x + 14.0 * sc, sh_y + 32.0 * sc, 14.0 * sc, 16.0 * sc);
                cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.7 * alpha);
                cairo_stroke(cr);
            }
        } else if (s.outfit_style == 3) {
            // Hoodie drawstrings + front kangaroo pocket
            cairo_move_to(cr, sh_x - 9.0 * sc, sh_y + 8.0 * sc); cairo_line_to(cr, sh_x - 10.0 * sc, sh_y + 38.0 * sc);
            cairo_move_to(cr, sh_x + 9.0 * sc, sh_y + 8.0 * sc); cairo_line_to(cr, sh_x + 10.0 * sc, sh_y + 38.0 * sc);
            cairo_set_source_rgba(cr, 0.98, 0.98, 0.99, alpha);
            cairo_set_line_width(cr, 3.0 * sc);
            cairo_stroke(cr);
            cairo_rectangle(cr, hip_x - 20.0 * sc, hip_y - 26.0 * sc, 40.0 * sc, 24.0 * sc);
            cairo_set_source_rgba(cr, s.top_sh_r, s.top_sh_g, s.top_sh_b, 0.65 * alpha);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.85 * alpha);
            cairo_set_line_width(cr, 2.2 * sc);
            cairo_stroke(cr);
        } else {
            // Collared shirt / Sweater vest V-neck & buttons
            cairo_new_path(cr);
            cairo_move_to(cr, sh_x - 16.0 * sc, sh_y + 1.0 * sc);
            cairo_line_to(cr, sh_x, sh_y + 24.0 * sc);
            cairo_line_to(cr, sh_x + 16.0 * sc, sh_y + 1.0 * sc);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, s.inner_r, s.inner_g, s.inner_b, alpha);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.08, 0.11, 0.18, 0.90 * alpha);
            cairo_set_line_width(cr, 2.2 * sc);
            cairo_stroke(cr);
            if (s.outfit_style == 0) {
                // Center button placket
                cairo_move_to(cr, sh_x, sh_y + 24.0 * sc);
                cairo_line_to(cr, hip_x, hip_y + 4.0 * sc);
                cairo_set_source_rgba(cr, s.top_sh_r, s.top_sh_g, s.top_sh_b, 0.85 * alpha);
                cairo_stroke(cr);
            }
        }
        cairo_restore(cr);
    }

    // 5. Head, Hair, Beard, Blinking Eyes & 6-Shape Phoneme Lip-Sync!
    hc_draw_face_and_hair(cr, &s, head_x, head_y, head_tilt, sc, t_s, speech_rms, action_id, alpha);

    // 6. Front Arm(s) over torso for crisp depth overlap!
    if (action_id == 5) {
        // For 'think', left arm folds across waist first, then right arm rises cleanly to chin!
        hc_draw_smooth_limb(cr, l_sh_x, arm_y, le_x, le_y, lh_x, lh_y, arm_w, ar_c, ag_c, ab_c, fr_c, fg_c, fb_c, alpha, s.is_stickman ? 0.0 : ink_w);
        hc_hand(cr, lh_x, lh_y, l_fa_a, -1.0, sc * (s.is_stickman ? 0.78 : 1.0), l_ptr, s.skin_r, s.skin_g, s.skin_b, alpha);
    }
    hc_draw_smooth_limb(cr, r_sh_x, arm_y, re_x, re_y, rh_x, rh_y, arm_w, ar_c, ag_c, ab_c, fr_c, fg_c, fb_c, alpha, s.is_stickman ? 0.0 : ink_w);
    hc_hand(cr, rh_x, rh_y, r_fa_a, 1.0, sc * (s.is_stickman ? 0.78 : 1.0), r_ptr, s.skin_r, s.skin_g, s.skin_b, alpha);

    return 0;
}
