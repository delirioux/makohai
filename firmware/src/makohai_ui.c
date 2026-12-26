/* SPDX-License-Identifier: GPL-3.0-only */
/* Makohai's screen and panel: one overview, a mixing desk of settings.
 *
 *   header 0..20     the group (PLAY, SOUND, TRACKER, SONG; EDIT and its lane), the bar in the phrase, the tempo
 *   title 22..58     the setting in large letters, its place in the group, the status (launch, break, next)
 *   lanes 58..148    all five lanes, always (SONG's KEY and ARC rows: the chords, the arc; EDIT: the step grid)
 *   knobs 148..240   KNOB 1..4: the setting for LEAD, PAD, BASS, DRUMS (SONG: four song or sfx settings)
 *
 * A group is a button: HOME play, FX sound, ARP tracker effects, GLO song and sfx; pressed again, the next
 * setting. PRESETS steps through the group's settings, ALGORITHM picks the lane the buttons act on (turning a
 * lane's knob picks it too), SELECT the tempo. SEL held: steps of 10.
 * Buttons: EDIT the lane's steps (again: back), PLAY start/stop (SEL+PLAY: from the top), SEQ launch, REC drop
 * (tap or hold; EDIT: grab, SEL+REC: clear), ENV fade the lane out and in (SEL+ENV: lock; EDIT: tie), LFO a new
 * idea (EDIT: generate, SEL+LFO: fresh), OCT-/OCT+ the keys' octave (both: reset), SAVE (SEL+SAVE: the audio
 * interrupt's time).
 * Keys: play the lane; on EDIT they enter steps. Never settings. */

#define RGBC(h) RGB(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)
#define SW(c) ((uint16_t)(((c) >> 8) | ((c) << 8)))
#include "knob_accel.h"
static const uint16_t LCOL[NLANE] = {RGBC(0x5fe3e8), RGBC(0xb49bff), RGBC(0xffb04a), RGBC(0xf0e07a), RGBC(0xff7a9a), RGBC(0x7ee88c)};
static const char *const LNAME[NLANE] = {"LEAD", "PAD", "BASS", "DRUMS", "SFX", "ARP"};
static const uint8_t LROW[NLANE] = {L_LEAD, L_ARP, L_PAD, L_BASS, L_DRUMS, L_SFX};   /* top to bottom on the screen */
static const char *const SXNAME[NSX] = {"WASH", "RISER", "IMPACT", "ZAP", "CRACKLE", "BITS", "SURF", "GALE"};
#define C_BG RGBC(0x020404)
#define C_FOOT RGBC(0x0b1414)
#define C_CYAN RGBC(0x3fe0e0)
#define C_CREAM RGBC(0xefe6c8)
#define C_MUTE RGBC(0x8fa3a0)
#define C_LIGHT RGBC(0xc9d6d3)
#define C_DIMG RGBC(0x5d7370)
#define C_GRID RGBC(0x16302f)

#define NOWX 60
#define PPS 4
#define HEAD_H 20                   /* the header: the group, the tempo, the bar in the phrase */
#define TITLE_Y 22                  /* the setting, large */
#define TITLE_H 36
#define LANE_Y 58                   /* six lanes of 14 + 1 */
#define LH 14
#define GAP 1
#define LANES_H 90
#define KNOB_Y 148                  /* KNOB 1..4, as the knobs sit on the panel */
#define KNOB_H 92
#define COL_W 60
static int32_t pan_y = LANE_Y, pan_h = LANES_H;    /* where the step grid, the song and the arc draw */

/* ---- the look (SETUP): a palette (MAKOHAI in its colours, or one colour in shades, as Felucca's) and the screen's
 * level. Every colour drawn passes through paint(). */
static const char *const PALN[6] = {"MAKOHAI", "AMBER", "GREEN", "CYAN", "RED", "MONO"};
static const uint8_t PALC[6][3] = {{0, 0, 0}, {255, 166, 40}, {120, 255, 146}, {140, 222, 255}, {255, 112, 92}, {226, 226, 226}};
static int32_t palette, screen_lvl = 100, glow_on = 1;
static uint16_t paint(uint16_t c)
{
    int32_t r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
    if (palette > 0 && palette < 6) {
        int32_t y = (r * 77 + g * 150 + b * 29) >> 8;
        r = PALC[palette][0] * y / 255; g = PALC[palette][1] * y / 255; b = PALC[palette][2] * y / 255;
    }
    if (screen_lvl < 100) { r = r * screen_lvl / 100; g = g * screen_lvl / 100; b = b * screen_lvl / 100; }
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

/* ---- the strip canvas */
#define STRIP_H 46u
static uint16_t cvb[2][240u * STRIP_H] __attribute__((section(".pool")));
static uint16_t *cvp;
static int32_t cy0, chh;
static uint32_t cvn;
static int32_t back_now;                                    /* BACK shows behind this frame (it fills each strip first) */
static void back_strip(void);
static void cs_begin(int32_t y0, int32_t h, uint16_t bg)
{
    uint32_t i, n = 240u * (uint32_t)h;
    uint16_t s = SW(paint(bg));
    cvp = cvb[cvn++ & 1u]; cy0 = y0; chh = h;
    for (i = 0; i < n; i++) cvp[i] = s;
    if (back_now) back_strip();
}
static void cs_end(void) { lcd_blit(0, (uint32_t)cy0, 240, (uint32_t)chh, cvp); }
static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j, x1 = x + w, y1 = y + h;
    uint16_t s = SW(paint(c));
    if (x < 0) x = 0;
    if (x1 > 240) x1 = 240;
    if (y < cy0) y = cy0;
    if (y1 > cy0 + chh) y1 = cy0 + chh;
    for (j = y; j < y1; j++) { uint16_t *p = cvp + (j - cy0) * 240; for (i = x; i < x1; i++) p[i] = s; }
}
static uint16_t cscale(uint16_t c, int32_t q8)                  /* a colour times q8/256 */
{
    int32_t r = (c >> 11) * q8 >> 8, g = (c >> 5 & 63) * q8 >> 8, b = (c & 31) * q8 >> 8;
    return (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b));
}
static void darken(int32_t x, int32_t y, int32_t w, int32_t h, int32_t q8)
{
    int32_t i, j, x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (x1 > 240) x1 = 240;
    if (y < cy0) y = cy0;
    if (y1 > cy0 + chh) y1 = cy0 + chh;
    for (j = y; j < y1; j++) { uint16_t *p = cvp + (j - cy0) * 240; for (i = x; i < x1; i++) p[i] = SW(cscale(SW(p[i]), q8)); }
}
static void outline(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c); fill(x, y, 1, h, c); fill(x + w - 1, y, 1, h, c);
}
static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, k;
    for (k = 0; k < 400; k++) {
        fill(x0, y0, 1, 1, c);
        if (x0 == x1 && y0 == y1) break;
        if (2 * e >= dy) { e += dy; x0 += sx; }
        if (2 * e <= dx) { e += dx; y0 += sy; }
    }
}
/* text in the platform's Terminus fonts (gfx.c): sc 1 = FONT_S (8 px a character, capitals 10 px high),
 * 2 = FONT_L (16 px a character, capitals 20 px; no small letters). y is the top of the capitals. */
static int32_t text(int32_t x, int32_t y, const char *s, uint16_t c, int32_t sc)
{
    const felucca_font_t *f = sc > 1 ? &FONT_L : &FONT_S;
    int32_t top = y - (sc > 1 ? 4 : 2);
    uint16_t sw = SW(paint(c));
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), w = f->bw[gi], bpr = (w + 1u) / 2u, gx, gy;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++) {
            int32_t yy = top + (int32_t)gy;
            uint16_t *row;
            if (yy < cy0 || yy >= cy0 + chh) continue;
            row = cvp + (yy - cy0) * 240;
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                int32_t xx = x - (int32_t)f->pad + (int32_t)gx;
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (v >= 8u && xx >= 0 && xx < 240) row[xx] = sw;
            }
        }
        x += f->adv[gi];
    }
    return x;
}
static int32_t text7(int32_t x, int32_t y, const char *s, uint16_t c)    /* FONT_S at 7 px a character (the cards) */
{
    char one[2] = {0, 0};
    for (; *s; s++) { one[0] = *s; text(x, y, one, c, 1); x += 7; }
    return x;
}
static int32_t tw7(const char *s) { int32_t n = 0; while (s[n]) n++; return n ? n * 7 - 1 : 0; }
static int32_t tw(const char *s, int32_t sc) { int32_t n = 0; while (s[n]) n++; return n ? n * (sc > 1 ? 16 : 8) - (sc > 1 ? 4 : 2) : 0; }
static void textc(int32_t cx, int32_t y, const char *s, uint16_t c, int32_t sc) { text(cx - tw(s, sc) / 2, y, s, c, sc); }
static void textr(int32_t rx, int32_t y, const char *s, uint16_t c, int32_t sc) { text(rx - tw(s, sc), y, s, c, sc); }

/* ---- strings */
static char *s_cat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *s_int(char *d, int32_t v)
{
    char t[12]; int32_t n = 0; uint32_t u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    if (v < 0) *d++ = '-';
    do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *d++ = t[--n];
    *d = 0; return d;
}
static char *s_pct(char *d, int32_t v) { d = s_int(d, v); return s_cat(d, "%"); }
static char *s_sign(char *d, int32_t v) { if (v >= 0) *d++ = '+'; return s_int(d, v); }

/* ---- UI state: the group, the setting in each group, the lane the buttons act on, EDIT */
enum { G_PLAY, G_SOUND, G_TRK, G_SONG, NGRP };
static const char *const GNAME[NGRP] = {"PLAY", "SOUND", "TRACKER", "SONG"};
static const uint16_t GCOL[NGRP] = {RGBC(0xefe6c8), RGBC(0x9ad04a), RGBC(0x6aa0ff), RGBC(0x3fe0e0)};
static int32_t grp = G_PLAY, rowi[NGRP], edit_on, sel = L_LEAD, debug_on;
static int32_t last_enc = -1, area_dirty = 1, kb_oct;
static uint32_t last_enc_ms, keys_down;
static int32_t cursor, entry_len = 1, entry_oct;
static char toast_s[48];
static uint32_t toast_until;
static int32_t save_pending, gen_count[NLANE];
static int ms_before(uint32_t t) { return (int32_t)(t - fm1_ms) > 0; }   /* not yet at t: right across the clock's wrap (49 days) */
static void toast(const char *s) { uint32_t i; for (i = 0; i < 47u && s[i]; i++) toast_s[i] = s[i]; toast_s[i] = 0; toast_until = fm1_ms + 1600u; }
static const char *const NN[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static const char *const WOBN[6] = {"OFF", "1/1", "1/2", "1/4", "1/8", "1/16"};
static const char *const DKN[NDK] = {"K", "S", "H", "T", "C", "X", "O", "M", "R"};   /* EDIT rows: kick, snare, hat, timpani, crash, clap, open hat, tom, rim */
static const char *const PSHORT[] = {"EPIC", "HYPER", "FUSION", "OLDSKOOL", "SYMPHONY", "TROPIC", "STEEL", "DRIFT", "FUNK", "RAVE",
                                     "DUB", "TRIBAL", "FABLE", "PC FM", "BOOGIE", "ZEN", "FACTORY", "AMIGA"};
typedef char pshort_count[sizeof PSHORT / sizeof PSHORT[0] == NPROF ? 1 : -1];
static const char *const SSHORT[13] = {"AUTO", "MAJOR", "MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYD", "LOCRIAN",
                                       "HARM MIN", "MEL MIN", "MAJ PENT", "MIN PENT", "BLUES"};
static void set_key(int32_t k) { key = fmodp(k, 12); key_off = key - 2 > 5 ? key - 14 : key - 2; invalidate(); }
static void set_bpm(int32_t b)
{
    if (clk_ext) return;                                    /* a MIDI clock comes in: it sets the tempo */
    if (b < 60) b = 60;
    if (b > 200) b = 200;
    seq_bpm = b;
    seq_step_len_q8 = 169344000u / (uint32_t)b;             /* 44100 * 60 / 4 * 256 / bpm */
}
static const char *inst_name(int32_t l, int32_t inst) { return l == L_SFX ? SXNAME[inst] : l == L_DRUMS ? KITS[inst].name : PATCH[inst].name; }
static int32_t inst_eff(int32_t l) { return fxu[l].inst >= 0 ? fxu[l].inst : l == L_SFX ? 0 : style_inst(l, ln[l].prof); }

/* ---- the knobs' functions: turn, and the value (and a second line) as the cards show them */
typedef void (*turn_fn)(int32_t d);
typedef void (*val_fn)(char *o);
typedef struct { const char *name; turn_fn turn; val_fn val, sub; void (*draw)(int32_t x); } card_t;   /* draw: a picture instead */
static int32_t clampi(int32_t v, int32_t a, int32_t b) { return v < a ? a : v > b ? b : v; }
/* EDIT reaches your part's bars and the one right after it (writing there makes the part a bar longer), up to MAXB */
static int32_t nav_bars(int32_t l) { return ln[l].up.bars < MAXB ? ln[l].up.bars + 1 : MAXB; }
static int32_t nav_steps(int32_t l) { return nav_bars(l) * 16; }
/* the knobs show four lanes side by side, in the screen's order; the window follows the marked lane */
static int32_t win;                                             /* the screen row of KNOB 1's lane: 0..NLANE-4 */
static int32_t lane_row(int32_t l) { int32_t r = 0; while (r < (int32_t)NLANE - 1 && LROW[r] != l) r++; return r; }
/* the keys follow the marked lane: their octave (OCT- / OCT+) moves to where this bar and the next play the most notes,
 * when the lane is marked (force) and, as it plays, when most of its notes have left the keys' range */
static void follow_oct(int32_t l, int force)
{
    int32_t in[5] = {0}, total = 0, o, best, b, cb = cur_bar();
    if (HITS(l)) return;
    for (b = cb; b <= cb + 1; b++) {
        const bar_t *B = bar_get(b);
        uint32_t i, j;
        if (!B) continue;
        for (i = 0; i < B->cnt[l]; i++)
            for (j = 0; j < B->ev[l][i].n && j < 3u; j++) {
                int32_t n = B->ev[l][i].note[j];
                total++;
                for (o = -2; o <= 2; o++) if (n >= 53 + 12 * o && n <= 79 + 12 * o) in[o + 2]++;
            }
    }
    if (!total) return;
    best = kb_oct;
    for (o = -2; o <= 2; o++) {
        int32_t d = o - kb_oct, db = best - kb_oct;
        if (in[o + 2] > in[best + 2] || (in[o + 2] == in[best + 2] && (d < 0 ? -d : d) < (db < 0 ? -db : db))) best = o;
    }
    if (best != kb_oct && (force || in[kb_oct + 2] * 2 < total)) { kb_oct = best; area_dirty = 1; }
}
static void set_sel(int32_t l)
{
    int32_t r;
    if (l == sel) return;
    sel = fmodp(l, NLANE);
    follow_oct(sel, 1);
    r = lane_row(sel);
    if (r < win) win = r;
    if (r > win + 3) win = r - 3;
    cursor = clampi(cursor, 0, nav_steps(sel) - 1);
    area_dirty = 1;
}
static void t_lprof(int32_t d) { ln[sel].prof = (uint8_t)fmodp(ln[sel].prof + (d > 0 ? 1 : -1), NPROF); invalidate(); }
static void v_lprof(char *o) { s_cat(o, PSHORT[ln[sel].prof]); }
static void t_prof(int32_t d)                                   /* playing: the next style (SEQ or BLEND bring it in); stopped: at once,
                                                                 * with a new song (MELODY at random on every lane) */
{
    target = fmodp(target + (d > 0 ? 1 : -1), NPROF);
    if (!seq_playing) {
        rng_t r;
        int32_t l;
        r.a = (sys_seed() ^ fm1_ms * 2654435761u) | 1u;
        for (l = 0; l < (int32_t)NLANE; l++) ln[l].mel = (uint8_t)((rnd(&r) >> 16) * 100u >> 16);
        launch_tempo = 1; commit_launch(); form_arm();
    }
    else invalidate();
}
static void v_prof(char *o) { s_cat(o, PSHORT[target]); }
static void t_blend(int32_t d) { blend = clampi(blend + (d > 0 ? 1 : -1), 0, 4); invalidate(); }
static void v_blend(char *o) { s_pct(o, blend * 25); }
static void t_dens(int32_t d) { ln[sel].dens = (uint8_t)clampi(ln[sel].dens + d, 0, 100); invalidate(); }
static void v_dens(char *o) { s_pct(o, ln[sel].dens); }
static void t_oct(int32_t d) { if (HITS(sel)) return; ln[sel].oct = (int8_t)clampi(ln[sel].oct + (d > 0 ? 1 : -1), -1, 1); invalidate(); }
static void v_oct(char *o) { if (HITS(sel)) s_cat(o, "--"); else s_sign(o, ln[sel].oct); }
static void t_inst(int32_t d)
{
    int32_t n = sel == L_SFX ? (int32_t)NSX : sel == L_DRUMS ? (int32_t)NKIT : (int32_t)NPATCH, v = fxu[sel].inst + 1;   /* 0 = AUTO */
    v = fmodp(v + (d > 0 ? 1 : -1), n + 1);
    fxu[sel].inst = v - 1;
    if (sel == L_SFX) invalidate();                     /* the sfx sound changes what is generated */
}
static void v_inst(char *o) { if (sel == L_SFX && fxu[sel].inst < 0) s_cat(o, "AUTO"); else s_cat(o, inst_name(sel, inst_eff(sel))); }
static void s_inst(char *o) { if (fxu[sel].inst < 0 && sel != L_SFX) s_cat(o, "AUTO"); }
static void v_filt(char *o) { int32_t f = fxu[sel].filt; if (!f) s_cat(o, "OFF"); else s_pct(o, f < 0 ? -f : f); }
static void s_filt(char *o) { int32_t f = fxu[sel].filt; s_cat(o, f < 0 ? "LOWPASS" : f > 0 ? "HIGHPASS" : ""); }
static void t_filt(int32_t d) { fxu[sel].filt = clampi(fxu[sel].filt + d, -100, 100); }
static void t_res(int32_t d) { fxu[sel].res = clampi(fxu[sel].res + d, 0, 100); }
static void v_res(char *o) { s_pct(o, fxu[sel].res); }
static void t_wob(int32_t d) { fxu[sel].wob = clampi(fxu[sel].wob + (d > 0 ? 1 : -1), 0, 5); }
static void v_wob(char *o) { s_cat(o, WOBN[fxu[sel].wob]); }
static void t_bright(int32_t d) { if (!HITS(sel)) fxu[sel].bright = clampi(fxu[sel].bright + d, 0, 100); }
static void v_bright(char *o) { if (HITS(sel)) s_cat(o, "--"); else s_pct(o, fxu[sel].bright); }
static void t_drive(int32_t d) { fxu[sel].drive = clampi(fxu[sel].drive + d, 0, 100); }
static void v_drive(char *o) { s_pct(o, fxu[sel].drive); }
static void t_send(int32_t d) { fxu[sel].send = clampi(fxu[sel].send + d, 0, 100); }
static void v_send(char *o) { s_pct(o, fxu[sel].send); }
static void t_mut(int32_t d) { if (sel != L_SFX) { fxu[sel].mutate = clampi(fxu[sel].mutate + d, 0, 100); invalidate(); } }
static void v_mut(char *o) { if (sel == L_SFX) s_cat(o, "--"); else s_pct(o, fxu[sel].mutate); }
static void s_mut(char *o) { if (sel != L_SFX) s_cat(o, fxu[sel].mutate ? "PER SONG" : "AS MADE"); }
static void t_vary(int32_t d) { fxu[sel].vary = clampi(fxu[sel].vary + d, 0, 100); }
static void v_vary(char *o) { s_pct(o, fxu[sel].vary); }
static void s_vary(char *o) { if (fxu[sel].vary) s_cat(o, VARYN[vary_char[sel]]); }
static void t_level(int32_t d) { fxu[sel].level = clampi(fxu[sel].level + d, 0, 100); }
static void v_level(char *o) { s_pct(o, fxu[sel].level); }
/* the tracker's effects: PORTA (1xx/2xx), VIBRATO (4xy), TREMOLO (7xy), TREMOR (Ixy), GATE (ECx), SWING (EDx), PAN (8xx) */
static void t_porta(int32_t d) { if (!HITS(sel)) fxu[sel].porta = clampi(fxu[sel].porta + d, -100, 100); }
static void v_porta(char *o) { if (HITS(sel)) s_cat(o, "--"); else s_int(o, fxu[sel].porta); }
static void s_porta(char *o) { if (!HITS(sel)) s_cat(o, fxu[sel].porta > 0 ? "UP" : fxu[sel].porta < 0 ? "DOWN" : "OFF"); }
static void t_vibr(int32_t d) { if (!HITS(sel)) fxu[sel].vibr = clampi(fxu[sel].vibr + d, 0, 100); }
static void v_vibr(char *o) { if (HITS(sel)) s_cat(o, "--"); else s_pct(o, fxu[sel].vibr); }
static void t_trem(int32_t d) { fxu[sel].trem = clampi(fxu[sel].trem + d, 0, 100); }
static void v_trem(char *o) { s_pct(o, fxu[sel].trem); }
static void s_trem(char *o) { if (fxu[sel].trem) s_cat(o, "8THS"); }
static void t_tremor(int32_t d) { fxu[sel].tremor = clampi(fxu[sel].tremor + (d > 0 ? 1 : -1), 0, 3); }
static void v_tremor(char *o) { static const char *const N[4] = {"OFF", "8THS", "16THS", "32NDS"}; s_cat(o, N[fxu[sel].tremor & 3]); }
static void t_gate(int32_t d) { if (!HITS(sel)) fxu[sel].gate = clampi(fxu[sel].gate + d, 0, 100); }
static void v_gate(char *o) { if (HITS(sel)) s_cat(o, "--"); else s_pct(o, fxu[sel].gate); }
static void s_gate(char *o) { if (!HITS(sel) && fxu[sel].gate) s_cat(o, "SHORTER"); }
static void t_swing(int32_t d) { fxu[sel].swing = clampi(fxu[sel].swing + d, 0, 100); }
static void v_swing(char *o) { s_pct(o, fxu[sel].swing); }
static void t_pan(int32_t d) { fxu[sel].pan = clampi(fxu[sel].pan + d, -100, 100); }
static void v_pan(char *o) { s_int(o, fxu[sel].pan); }
static void s_pan(char *o) { s_cat(o, fxu[sel].pan > 0 ? "RIGHT" : fxu[sel].pan < 0 ? "LEFT" : "MIDDLE"); }
static void t_apan(int32_t d) { fxu[sel].autopan = clampi(fxu[sel].autopan + d, 0, 100); }
static void v_apan(char *o) { s_pct(o, fxu[sel].autopan); }
static void s_apan(char *o) { s_cat(o, !fxu[sel].autopan ? "OFF" : fxu[sel].aprate ? "SWEEP" : "PER NOTE"); }
static const char *const APRN[8] = {"NOTE", "8 BARS", "4 BARS", "2 BARS", "1/1", "1/2", "1/4", "1/8"};
static void t_aprate(int32_t d) { fxu[sel].aprate = clampi(fxu[sel].aprate + (d > 0 ? 1 : -1), 0, 7); }
static void v_aprate(char *o) { s_cat(o, APRN[fxu[sel].aprate & 7]); }
static void s_aprate(char *o) { s_cat(o, fxu[sel].aprate ? "A CYCLE" : "FLIPS"); }
static void t_slide(int32_t d) { if (!HITS(sel)) fxu[sel].slide = clampi(fxu[sel].slide + d, 0, 100); }
static void v_slide(char *o) { if (HITS(sel)) s_cat(o, "--"); else s_pct(o, fxu[sel].slide); }
static void t_rtg(int32_t d) { fxu[sel].retrig = clampi(fxu[sel].retrig + d, 0, 100); }
static void v_rtg(char *o) { s_pct(o, fxu[sel].retrig); }
static void t_rate(int32_t d) { fxu[sel].rtg_rate = clampi(fxu[sel].rtg_rate + (d > 0 ? 1 : -1), 1, 3); }
static void v_rate(char *o) { o = s_cat(o, "X"); s_int(o, fxu[sel].rtg_rate); }
static void t_crush(int32_t d) { fxu[sel].crush = clampi(fxu[sel].crush + d, 0, 100); }
static void v_crush(char *o) { s_pct(o, fxu[sel].crush); }
static void t_echo(int32_t d) { fxu[sel].echo = clampi(fxu[sel].echo + d, 0, 100); }
static void v_echo(char *o) { s_pct(o, fxu[sel].echo); }
static void t_step(int32_t d) { cursor = clampi(cursor + d, 0, nav_steps(sel) - 1); area_dirty = 1; }
static void v_step(char *o) { s_int(o, (cursor & 15) + 1); }
static void s_step(char *o) { s_cat(o, "OF 16"); }
static void t_len(int32_t d) { entry_len = clampi(entry_len + (d > 0 ? 1 : -1), 1, 16); }
static void v_len(char *o) { s_int(o, entry_len); }
static void t_bar(int32_t d) { int32_t b = clampi((cursor >> 4) + (d > 0 ? 1 : -1), 0, nav_bars(sel) - 1); cursor = b * 16 + (cursor & 15); area_dirty = 1; }
static void v_bar(char *o) { s_int(o, (cursor >> 4) + 1); }
static void s_bar(char *o)
{
    int32_t b = cursor >> 4, n = ln[sel].up.bars;
    if (b >= n) s_cat(o, "NEW");
    else if (n >= MAXB && b == n - 1) s_cat(o, "FULL");
    else { o = s_cat(o, "OF "); s_int(o, n); }
}
static void t_use(int32_t d) { ln[sel].up.on = (uint8_t)(d > 0); invalidate_now(); }
static void v_use(char *o) { s_cat(o, ln[sel].up.on ? "YOURS" : "PROFILE"); }
static void t_key(int32_t d) { set_key(key + (d > 0 ? 1 : -1)); }
static void v_key(char *o) { s_cat(o, NN[key]); }
static void t_scale(int32_t d)
{
    int32_t was = scale_is_major(scale_sel);
    scale_sel = fmodp(scale_sel + (d > 0 ? 1 : -1), NSCALE);
    if (!scale_sel) prog_sel = 0;
    else if (!prog_sel || scale_is_major(scale_sel) != was) prog_sel = 1;   /* the first suggestion that fits */
    invalidate();
}
static void v_scale(char *o) { s_cat(o, SSHORT[scale_sel]); }
static void numeral(char *o, int32_t root, const int8_t *t)
{
    static const char *const NUM[12] = {"I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"};
    const char *n = NUM[root % 12];
    int32_t minor = t[1] == 3;
    for (; *n; n++) *o++ = (char)(minor && (*n == 'I' || *n == 'V') ? *n + 32 : *n);
    if (t[1] == 7) *o++ = '5';
    else if (t[2] == 6) *o++ = 'o';
    else if (t[2] == 8) *o++ = '+';
    *o = 0;
}
static void t_prog(int32_t d)
{
    if (!scale_sel) scale_sel = 2;                          /* a progression needs a scale: start from minor */
    prog_sel = fmodp(prog_sel + (d > 0 ? 1 : -1), NPROG + 1);
    if (!prog_sel) scale_sel = 0;
    invalidate();
}
static void v_prog(char *o) { if (!prog_sel) s_cat(o, "AUTO"); else { o = s_int(o, prog_sel); o = s_cat(o, " OF "); s_int(o, NPROG); } }
static void t_bpc(int32_t d) { bpc = clampi(bpc + (d > 0 ? 1 : -1), 1, 4); invalidate(); }
static void v_bpc(char *o) { s_int(o, bpc); }
static void t_arc(int32_t d) { int32_t was = arc_on; arc_on = d > 0; if (arc_on && !was) arc_restart(cur_bar() + 1); if (seq_playing) invalidate(); else form_arm(); }
static void v_arc(char *o) { s_cat(o, arc_on ? "ON" : "OFF"); }
static void t_build(int32_t d) { build_ph = clampi(build_ph + (d > 0 ? 1 : -1), 2, 16); invalidate(); }
static void v_build(char *o) { s_int(o, build_ph); }
static void s_phr(char *o) { s_cat(o, "PHRASES"); }
static void t_peak(int32_t d) { peak_ph = clampi(peak_ph + (d > 0 ? 1 : -1), 1, 8); invalidate(); }
static void v_peak(char *o) { s_int(o, peak_ph); }
static void t_energy(int32_t d) { energy = clampi(energy + d, -50, 50); invalidate(); }
static void v_energy(char *o) { if (energy) s_sign(o, energy); else s_cat(o, "0"); }
static void t_space(int32_t d) { space = clampi(space + d, 0, 100); }
static void v_space(char *o) { s_pct(o, space); }
static void s_blend(char *o) { static const char *const W[5] = {"", "DRUMS", "+BASS", "+PAD", "ALL"}; s_cat(o, W[blend]); }
/* the four musical knobs of a channel (as Tuna's): MELODY which idea, RHYTHM sparse..busy, PITCH narrow..wide and
 * high, CHANGE how soon it brings new material; at once, from the next step */
/* the arp lane's settings, as heard: the pattern MELODY gives, the step RHYTHM gives, the octaves PITCH gives */
static void s_apat(char *o)
{
    static const char *const N[NAP] = {"UP", "DOWN", "UP-DOWN", "ALBERTI", "BROKEN", "RANDOM"};
    s_cat(o, N[(PROF[ln[L_ARP].prof].arp[0] + ln[L_ARP].mel) % NAP]);
}
static void s_astep(char *o)
{
    int32_t st = PROF[ln[L_ARP].prof].arp[1];
    if (ln[L_ARP].rhy >= 75 && st > 1) st /= 2; else if (ln[L_ARP].rhy < 25 && st < 4) st *= 2;
    s_cat(o, st == 1 ? "16THS" : st == 2 ? "8THS" : "QUARTERS");
}
static void s_aoct(char *o)
{
    int32_t oc = PROF[ln[L_ARP].prof].arp[2] + (ln[L_ARP].pit >= 75) - (ln[L_ARP].pit < 25);
    oc = oc < 1 ? 1 : oc > 3 ? 3 : oc;
    o = s_int(o, oc); s_cat(o, oc == 1 ? " OCTAVE" : " OCTAVES");
}
static void t_mel(int32_t d) { ln[sel].mel = (uint8_t)fmodp(ln[sel].mel + d, 100); invalidate(); }
static void v_mel(char *o) { s_int(o, ln[sel].mel); }
static void s_mel(char *o) { if (sel == L_ARP) s_apat(o); }       /* the arp: the pattern it gives */
static void t_rhy(int32_t d) { ln[sel].rhy = (uint8_t)clampi(ln[sel].rhy + d, 0, 100); invalidate(); }
static void v_rhy(char *o) { s_pct(o, ln[sel].rhy); }
static void s_rhy(char *o) { if (sel == L_ARP) { s_astep(o); return; } s_cat(o, ln[sel].rhy < 34 ? "SLOW" : ln[sel].rhy < 67 ? "MIDDLE" : "BUSY"); }
static void t_pit(int32_t d) { ln[sel].pit = (uint8_t)clampi(ln[sel].pit + d, 0, 100); invalidate(); }
static void v_pit(char *o) { s_pct(o, ln[sel].pit); }
static void s_pit(char *o)
{
    if (sel == L_ARP) { s_aoct(o); return; }
    if (HITS(sel)) { s_cat(o, ln[sel].pit > 60 ? "TIMPANI" : ""); return; }       /* the drums: timpani on the off-beats */
    s_cat(o, ln[sel].pit < 34 ? "STEPS" : ln[sel].pit < 67 ? "LEAPS" : ln[sel].pit > 80 ? "HIGH" : "WIDE");
}
static void t_chg(int32_t d) { ln[sel].chg = (uint8_t)clampi(ln[sel].chg + d, 0, 100); invalidate(); }
static void v_chg(char *o) { s_pct(o, ln[sel].chg); }
static void s_chg(char *o) { s_cat(o, ln[sel].chg < 10 ? "FROZEN" : ln[sel].chg < 40 ? "64 BARS" : ln[sel].chg < 70 ? "32 BARS" : "16 BARS"); }
static void t_auto(int32_t d) { auto_drop = d > 0; invalidate(); }
static void v_auto(char *o) { s_cat(o, auto_drop ? "ON" : "OFF"); }
/* EDIT's second row: FILL (the style LFO fills the lane from; OWN = the lane's) and COPY (the lane SEQ copies from) */
static int32_t copy_src = L_LEAD;
static void t_fill(int32_t d) { fill_style = fmodp(fill_style + 1 + (d > 0 ? 1 : -1), NPROF + 1) - 1; }
static void v_fill(char *o) { s_cat(o, fill_style < 0 ? "OWN" : PSHORT[fill_style]); }
static void s_fill(char *o) { s_cat(o, "BY LFO"); }
static void t_csrc(int32_t d) { copy_src = fmodp(copy_src + (d > 0 ? 1 : -1), NLANE); }
static void v_csrc(char *o) { s_cat(o, LNAME[copy_src]); }
static void s_csrc(char *o) { s_cat(o, ln[copy_src].up.on ? "BY SEQ" : "NO PART"); }
/* AFTER: what plays past your last bar; REPEAT: the bar before into this one, then on to the next (turn right) */
static void t_after(int32_t d) { ln[sel].up.after = (uint8_t)fmodp(ln[sel].up.after + (d > 0 ? 1 : -1), NAF); ln[sel].up.ver++; invalidate_now(); }
static void v_after(char *o) { static const char *const N[NAF] = {"LOOP", "PROFILE", "MY STYLE"}; s_cat(o, N[ln[sel].up.after % NAF]); }
static void s_after(char *o) { o = s_cat(o, "AFTER "); s_int(o, ln[sel].up.bars); }
static void t_rep(int32_t d)
{
    int32_t b = cursor >> 4;
    if (d <= 0) return;
    if (b < 1) { toast("REPEAT: FROM BAR 2 ON"); return; }
    undo_save(sel, -1);
    if (!pat_repeat(sel, b)) { toast("FULL"); return; }
    if (b + 1 < nav_bars(sel)) cursor = (b + 1) * 16 + (cursor & 15);
    area_dirty = 1;
}
static void v_rep(char *o) { s_cat(o, "TURN"); }
static void s_rep(char *o) { int32_t b = cursor >> 4; if (b < 1) s_cat(o, "FROM BAR 2"); else { o = s_cat(o, "BAR "); s_int(o, b); } }


/* ---- the settings. A lane group's setting is one row of the desk: KNOB 1..4 set it for LEAD, PAD, BASS, DRUMS.
 * SONG's rows are four settings each, of the song or of the sfx lane. The functions act on `sel`: drawing sets it
 * for the column and puts it back, turning a lane's knob leaves it there (the lane you touch is the lane). */
static const card_t ROW_PLAY[] = {                              /* the mix, the lane's character, the music, how soon it changes */
    {"VOLUME", t_level, v_level, 0}, {"STYLE", t_lprof, v_lprof, 0}, {"SOUND", t_inst, v_inst, s_inst},
    {"MELODY", t_mel, v_mel, s_mel}, {"RHYTHM", t_rhy, v_rhy, s_rhy}, {"PITCH", t_pit, v_pit, s_pit},
    {"DENSITY", t_dens, v_dens, 0}, {"OCTAVE", t_oct, v_oct, 0}, {"CHANGE", t_chg, v_chg, s_chg}};
static const card_t ROW_SOUND[] = {                             /* the room, the filter with its own two, the tone, the rough ones, VARY */
    {"REVERB", t_send, v_send, 0}, {"FILTER", t_filt, v_filt, s_filt}, {"RESO", t_res, v_res, 0}, {"WOBBLE", t_wob, v_wob, 0},
    {"BRIGHT", t_bright, v_bright, 0}, {"DRIVE", t_drive, v_drive, 0}, {"CRUSH", t_crush, v_crush, 0}, {"VARY", t_vary, v_vary, s_vary},
    {"MUTATE", t_mut, v_mut, s_mut}};
static void t_aglide(int32_t d) { if (sel == L_LEAD) { fxu[sel].aglide = clampi(fxu[sel].aglide + d, 0, 100); invalidate(); } }
static void v_aglide(char *o) { if (sel != L_LEAD) s_cat(o, "--"); else s_pct(o, fxu[sel].aglide); }
static void s_aglide(char *o) { if (sel == L_LEAD) s_cat(o, "BY STYLE"); }
static const card_t ROW_TRK[] = {                               /* place and groove, echo, the pitch, the volume, the repeats */
    {"PAN", t_pan, v_pan, s_pan}, {"AUTOPAN", t_apan, v_apan, s_apan}, {"PAN RATE", t_aprate, v_aprate, s_aprate}, {"SWING", t_swing, v_swing, 0}, {"ECHO", t_echo, v_echo, 0}, {"SLIDE", t_slide, v_slide, 0},
    {"GLIDES", t_aglide, v_aglide, s_aglide}, {"PORTA", t_porta, v_porta, s_porta}, {"VIBRATO", t_vibr, v_vibr, 0},
    {"TREMOLO", t_trem, v_trem, s_trem}, {"TREMOR", t_tremor, v_tremor, 0}, {"GATE", t_gate, v_gate, s_gate},
    {"RETRIG", t_rtg, v_rtg, 0}, {"RATE", t_rate, v_rate, 0}};
typedef struct { const char *name; int8_t lane; card_t c[4]; } srow_t;     /* lane: -1 the song, else that lane's */
enum { SR_LIVE, SR_KEY, SR_ARC };
static void t_set(int32_t d); static void v_set(char *o); static void s_set(char *o);
static void t_setload(int32_t d); static void v_setload(char *o); static void t_setstore(int32_t d); static void v_setstore(char *o);
static void t_setclear(int32_t d); static void v_setclear(char *o); static void s_setclear(char *o);
static const srow_t ROW_SONG[] = {
    {"LIVE", -1, {{"STYLE", t_prof, v_prof, 0}, {"BLEND", t_blend, v_blend, s_blend}, {"ENERGY", t_energy, v_energy, 0}, {"SPACE", t_space, v_space, 0}}},
    {"KEY", -1, {{"KEY", t_key, v_key, 0}, {"SCALE", t_scale, v_scale, 0}, {"CHORDS", t_prog, v_prog, 0}, {"BARS/CH", t_bpc, v_bpc, 0}}},
    {"ARC", -1, {{"ARC", t_arc, v_arc, 0}, {"BUILD", t_build, v_build, s_phr}, {"PEAK", t_peak, v_peak, s_phr}, {"AUTODROP", t_auto, v_auto, 0}}},
    {"SETS", -1, {{"SET", t_set, v_set, s_set}, {"LOAD", t_setload, v_setload, 0}, {"STORE", t_setstore, v_setstore, 0}, {"CLEAR", t_setclear, v_setclear, s_setclear}}},
};
/* EDIT's pages: NOTES, FX (the effect column), PART, BAR (its tools), RANGE (copy, paste, clear bars) */
static void t_undo(int32_t d) { (void)d; if (pat_undo()) { toast("UNDONE"); cursor = clampi(cursor, 0, nav_steps(sel) - 1); } else toast("NOTHING TO UNDO"); area_dirty = 1; }
static void v_undo(char *o) { s_cat(o, undo_l >= 0 ? "TURN" : "NONE"); }
static void s_undo(char *o) { if (undo_l >= 0) s_cat(o, LNAME[undo_l]); }
static const char *const FXN[NFX] = {"--", "VOL", "SLIDE", "UP", "DOWN", "VIB", "RETRIG", "CUT", "DELAY"};
static void t_fxc(int32_t d)
{
    uint8_t *f = &ubar[sel][cursor >> 4].fx[cursor & 15];
    int32_t c = fmodp((*f >> 4) + (d > 0 ? 1 : -1), NFX), v = *f & 15;
    undo_save(sel, 1 << 20 | cursor);
    if (c && !(*f >> 4)) v = c == FX_VOL ? 12 : c == FX_CUT ? 2 : c == FX_RETRIG ? 3 : c == FX_DELAY ? 4 : 8;   /* a sensible start */
    *f = (uint8_t)(c << 4 | v);
    if (c) pat_touched(sel, cursor >> 4); else { ln[sel].up.ver++; invalidate_now(); }
}
static void v_fxc(char *o) { s_cat(o, FXN[(ubar[sel][cursor >> 4].fx[cursor & 15] >> 4) % NFX]); }
static void s_fxc(char *o) { o = s_cat(o, "STEP "); s_int(o, (cursor & 15) + 1); }
static void t_fxv(int32_t d)
{
    uint8_t *f = &ubar[sel][cursor >> 4].fx[cursor & 15];
    if (!(*f >> 4)) return;
    undo_save(sel, 2 << 20 | cursor);
    *f = (uint8_t)((*f & 0xF0u) | (uint32_t)clampi((*f & 15) + d, 0, 15));
    ln[sel].up.ver++; invalidate_now();
}
static void v_fxv(char *o) { uint8_t f = ubar[sel][cursor >> 4].fx[cursor & 15]; if (!(f >> 4)) s_cat(o, "--"); else s_int(o, f & 15); }
static void s_fxv(char *o)
{
    uint8_t f = ubar[sel][cursor >> 4].fx[cursor & 15];
    uint32_t c = f >> 4, v = f & 15u;
    if (c == FX_VOL) { o = s_int(o, (int32_t)((v + 1u) * 100u / 16u)); s_cat(o, "%"); }
    else if (c == FX_UP || c == FX_DOWN || c == FX_VIB) s_cat(o, v < 6 ? "GENTLE" : v < 11 ? "MEDIUM" : "STRONG");
    else if (c == FX_RETRIG) { o = s_cat(o, "EVERY "); o = s_int(o, (int32_t)v); s_cat(o, "/6"); }
    else if (c == FX_CUT) { o = s_cat(o, "AFTER "); o = s_int(o, (int32_t)v); s_cat(o, "/4"); }
    else if (c == FX_DELAY) { o = s_int(o, (int32_t)v); s_cat(o, "/16 LATE"); }
}
static void t_trans(int32_t d) { if (HITS(sel) || (cursor >> 4) >= ln[sel].up.bars) return; undo_save(sel, 3 << 20 | (cursor >> 4)); pat_transpose(sel, cursor >> 4, d > 0 ? 1 : -1); }
static void v_trans(char *o) { s_cat(o, HITS(sel) ? "--" : "TURN"); }
static void s_trans(char *o) { if (!HITS(sel)) s_cat(o, "SCALE STEPS"); }
static void t_shift(int32_t d) { if ((cursor >> 4) >= ln[sel].up.bars) return; undo_save(sel, 4 << 20 | (cursor >> 4)); pat_shift(sel, cursor >> 4, d > 0 ? 1 : -1); }
static void v_shift(char *o) { s_cat(o, "TURN"); }
static void s_shift(char *o) { s_cat(o, "BY 16THS"); }
static void t_insdel(int32_t d)
{
    int32_t b = cursor >> 4;
    undo_save(sel, -1);
    if (d > 0) { if (!pat_insert(sel, b)) toast("FULL"); else toast("A BAR IN"); }
    else if (pat_delete(sel, b)) { toast("A BAR OUT"); cursor = clampi(cursor, 0, nav_steps(sel) - 1); }
    area_dirty = 1;
}
static void v_insdel(char *o) { s_cat(o, "TURN"); }
static void s_insdel(char *o) { s_cat(o, "R: IN L: OUT"); }
static int32_t range_from, range_to, clear_turns;
static void t_from(int32_t d) { range_from = clampi(range_from + d, 0, ln[sel].up.bars - 1); if (range_to < range_from) range_to = range_from; }
static void v_from(char *o) { s_int(o, clampi(range_from, 0, ln[sel].up.bars - 1) + 1); }
static void t_to(int32_t d) { range_to = clampi(range_to + d, 0, ln[sel].up.bars - 1); if (range_from > range_to) range_from = range_to; }
static void v_to(char *o) { s_int(o, clampi(range_to, 0, ln[sel].up.bars - 1) + 1); }
static void s_range(char *o) { o = s_cat(o, "OF "); s_int(o, ln[sel].up.bars); }
static void t_paste(int32_t d)
{
    int32_t f = clampi(range_from, 0, ln[sel].up.bars - 1), t = clampi(range_to, f, ln[sel].up.bars - 1), n;
    char m[32], *o;
    if (d <= 0) return;
    undo_save(sel, -1);
    n = pat_paste(sel, f, t, cursor >> 4);
    if (!n) { toast("NOT HERE"); return; }
    o = s_int(m, n); o = s_cat(o, n == 1 ? " BAR AT " : " BARS AT "); s_int(o, (cursor >> 4) + 1); toast(m);
    area_dirty = 1;
}
static void v_paste(char *o) { s_cat(o, "TURN"); }
static void s_paste(char *o) { o = s_cat(o, "AT BAR "); s_int(o, (cursor >> 4) + 1); }
static void t_clear(int32_t d)                                  /* three clicks to the right: the range cleared */
{
    int32_t f = clampi(range_from, 0, ln[sel].up.bars - 1), t = clampi(range_to, f, ln[sel].up.bars - 1);
    clear_turns = d > 0 ? clear_turns + 1 : 0;
    if (clear_turns < 3) return;
    clear_turns = 0;
    undo_save(sel, -1);
    pat_clear_range(sel, f, t);
    cursor = clampi(cursor, 0, nav_steps(sel) - 1);
    toast(f == 0 && t >= ln[sel].up.bars - 1 ? "PART CLEARED" : "BARS CLEARED");
    area_dirty = 1;
}
static void v_clear(char *o) { if (!clear_turns) s_cat(o, "TURN"); else { o = s_int(o, 3 - clear_turns); s_cat(o, " MORE"); } }
static void s_clear(char *o) { s_cat(o, "3 RIGHT"); }
static const card_t ROW_EDIT[5][4] = {
    {{"STEP", t_step, v_step, s_step}, {"BAR", t_bar, v_bar, s_bar}, {"LENGTH", t_len, v_len, 0}, {"UNDO", t_undo, v_undo, s_undo}},
    {{"STEP", t_step, v_step, s_step}, {"BAR", t_bar, v_bar, s_bar}, {"EFFECT", t_fxc, v_fxc, s_fxc}, {"VALUE", t_fxv, v_fxv, s_fxv}},
    {{"PATTERN", t_use, v_use, 0}, {"AFTER", t_after, v_after, s_after}, {"FILL", t_fill, v_fill, s_fill}, {"COPY", t_csrc, v_csrc, s_csrc}},
    {{"REPEAT", t_rep, v_rep, s_rep}, {"TRANSPOSE", t_trans, v_trans, s_trans}, {"SHIFT", t_shift, v_shift, s_shift}, {"BARS", t_insdel, v_insdel, s_insdel}},
    {{"FROM", t_from, v_from, s_range}, {"TO", t_to, v_to, s_range}, {"PASTE", t_paste, v_paste, s_paste}, {"CLEAR", t_clear, v_clear, s_clear}}};
static const char *const EDIT_PAGE[5] = {"NOTES", "FX", "PART", "BAR", "RANGE"};
static int32_t edit_row, rec_on;                               /* the EDIT page; RECORD (REC on EDIT) */
/* ---- the pictures: on SETUP's free knobs, and full screen in DEMO (SEL + HOME). Each draws into the current view
 * (where on the screen, how large, and its pixel size: 2 makes the per-pixel ones chunky and four times cheaper);
 * the sound is read once a frame (vis_prep), then each strip of the screen draws its part. During a cut the outgoing
 * picture draws where the cut's mask says "not yet", the incoming one where it says "now". All in integers */
#define VIS_Y (KNOB_Y + 20)
#define VIS_H (KNOB_H - 24)
#define VIS_W (COL_W - 6)
#define SC_N 28                                     /* SCOPE: points a trace, traces kept */
#define SC_K 10
#define LS_N 16                                     /* SPECTRUM: rows of the landscape */
#define GO_N 96                                     /* STEREO: points a frame */
#define FIRE_W 60
#define FIRE_H 62
#define TQ 64                                       /* TUNNEL: a quarter's table, TQ x TQ */
static int8_t sc_hist[SC_K][SC_N];
static int32_t vis_lane[NLANE], vis_out[2], vis_band[8], sc_head, ls_head;
static uint8_t ls_hist[LS_N][8];
static int8_t go_pt[3][GO_N][2];                    /* the last three frames of left/right points */
static uint32_t vis_t, vis_rng = 0x9E3779B9u, go_head;
static int32_t star_x[48], star_y[48], star_z[48], vis_hit;
static uint16_t vpal[64], wpal[64], fpal[64];       /* three ramps, already painted (the palette, the screen level) */
static uint8_t tq_ang[TQ][TQ] __attribute__((section(".pool"))), tq_dep[TQ][TQ] __attribute__((section(".pool")));
static uint8_t flame[FIRE_H][FIRE_W] __attribute__((section(".pool")));
#define BOB_N 80                                    /* SHADEBOBS: the field they paint, BOB_N x BOB_N */
static uint8_t bobf[BOB_N][BOB_N] __attribute__((section(".pool")));
static uint16_t hpal[64];                           /* a ramp all round the colours, for the bobs */
static uint16_t spal[16], mpal[SCROLL_H];           /* STATUE: the marble, the scroller's chrome by row */
static int8_t dot_sph[96][3], dot_tor[96][3];
static int32_t vis_ready, logo_dark;
static int32_t vx0, vy0, vw, vh, vps = 1;           /* the view */
enum { TR_FLASH, TR_BLINDS, TR_WIPE, TR_DISSOLVE, TR_IRIS, TR_DIP, TR_PUSH, NTR };
static int32_t tr_on, tr_type, tr_p, tr_side;       /* a cut: its kind, how far (0..256), which side draws now */

static uint32_t vis_rand(void) { vis_rng ^= vis_rng << 13; vis_rng ^= vis_rng >> 17; vis_rng ^= vis_rng << 5; return vis_rng; }
static int32_t vis_fall(int32_t now, int32_t was) { return now > was ? now : was * 13 / 16; }   /* up at once, down slowly */
static int32_t vsin(uint32_t a) { return SIN[a & 1023u]; }                  /* Q15, 1024 a turn */
static int32_t vcos(uint32_t a) { return SIN[(a + 256u) & 1023u]; }
static int32_t isqrt(int32_t v)
{
    int32_t r = 0, b = 1 << 30;
    if (v <= 0) return 0;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}
static uint16_t vramp(int32_t i, uint32_t c0, uint32_t c1, uint32_t c2)      /* 0..63 through three colours */
{
    uint32_t a = i < 32 ? c0 : c1, b = i < 32 ? c1 : c2;
    int32_t f = (i & 31) * 8, r = (int32_t)(a >> 16) + (((int32_t)(b >> 16) - (int32_t)(a >> 16)) * f >> 8);
    int32_t g = (int32_t)(a >> 8 & 255u) + (((int32_t)(b >> 8 & 255u) - (int32_t)(a >> 8 & 255u)) * f >> 8);
    int32_t bl = (int32_t)(a & 255u) + (((int32_t)(b & 255u) - (int32_t)(a & 255u)) * f >> 8);
    return SW(paint(RGB(r, g, bl)));
}
static void vis_init(void)                                                    /* the tables, once */
{
    int32_t x, y, i, j, best = 1 << 30;
    for (y = 0; y < TQ; y++)                                                  /* a quarter of the tunnel: the rest mirrors it */
        for (x = 0; x < TQ; x++) {
            int32_t d = isqrt(x * x + y * y);
            tq_ang[y][x] = (uint8_t)(x == 0 && y == 0 ? 0 : x >= y ? 32 * y / x : 64 - 32 * x / y);
            tq_dep[y][x] = (uint8_t)(d < 3 ? 255 : 1024 / d > 255 ? 255 : 1024 / d);
        }
    for (i = 0; i < 8; i++)                                                   /* a ball of 8 rings of 12, a ring of 12 tubes */
        for (j = 0; j < 12; j++) {
            uint32_t la = (uint32_t)(i * 1024 / 8 / 2 + 32), lo = (uint32_t)(j * 1024 / 12), tu = (uint32_t)(i * 1024 / 8);
            int32_t r = vsin(la) * 22 >> 15;
            dot_sph[i * 12 + j][0] = (int8_t)(r * vcos(lo) >> 15); dot_sph[i * 12 + j][1] = (int8_t)(vcos(la) * 22 >> 15); dot_sph[i * 12 + j][2] = (int8_t)(r * vsin(lo) >> 15);
            r = 17 + (vcos(tu) * 7 >> 15);
            dot_tor[i * 12 + j][0] = (int8_t)(r * vcos(lo) >> 15); dot_tor[i * 12 + j][1] = (int8_t)(vsin(tu) * 7 >> 15); dot_tor[i * 12 + j][2] = (int8_t)(r * vsin(lo) >> 15);
        }
    for (i = 0; i < 16; i++) {                                                /* the logo's darkest colour (it may be there more than once): */
        int32_t c = LOGO_PAL[i], l = ((c >> 11) * 2 + ((c >> 5) & 63) + (c & 31) * 2);   /* where the bars show through */
        if (l < best) { best = l; logo_dark = 1 << i; } else if (l == best) logo_dark |= 1 << i;
    }
    vis_ready = 1;
}
static void vis_prep(void)
{
    static const uint8_t KBAND[] = {0, 0, 0, 4, 7, 6, 1, 5, 7, 2, 5, 5, 4, 1, 3, 6, 6, 3, 5};   /* a drum's or a noise's band, by kind */
    static int16_t sl[256], sr[256];
    int32_t b[8], trig = 0, l, k, peak = 1, x, y;
    uint32_t w = scope_w, i;
    static uint32_t prep_ms = 0xFFFFFFFFu;
    if (prep_ms == fm1_ms) return;                                            /* once a frame, whoever asks */
    prep_ms = fm1_ms;
    if (!vis_ready) vis_init();
    vis_t++;
    vis_hit = (int32_t)(fm1_ms - lane_hit_ms[L_DRUMS]) < 100 && seq_playing;
    for (k = 0; k < 64; k++) {
        vpal[k] = vramp(k, 0x020818u, 0x1aa0c8u, 0xf0fbffu); wpal[k] = vramp(k, 0x14062au, 0xc03a8cu, 0xffd27au);
        fpal[k] = k < 32 ? vramp(k, 0x000000u, 0x200000u, 0xd02800u) : vramp(k, 0x000000u, 0xd02800u, 0xfff0a0u);
        hpal[k] = vramp(k < 32 ? k * 2 : (63 - k) * 2, 0x1a0a40u, 0xff3d8bu, 0xffe08au);   /* there and back: the wrap is seamless */
        if (k < 16) spal[k] = vramp(k * 63 / 15, 0x14110cu, 0x8f887au, 0xfff8eau);   /* warm marble */
        if (k < SCROLL_H) mpal[k] = k < SCROLL_H / 2 ? vramp(k * 63 / (SCROLL_H / 2 - 1), 0x2a4a80u, 0x9fc4ffu, 0xffffffu)   /* chrome: a sky above */
                                                      : vramp((k - SCROLL_H / 2) * 63 / (SCROLL_H / 2 - 1), 0x3a2410u, 0xb07a30u, 0xfff0b0u);   /* the ground below */
    }
    for (i = 0; i < 256u; i++) { sl[i] = scope_l[(w + i) & 255u]; sr[i] = scope_r[(w + i) & 255u]; }   /* oldest first */
    for (i = 1; i < 144u; i++) if (sl[i - 1] + sr[i - 1] < 0 && sl[i] + sr[i] >= 0) { trig = (int32_t)i; break; }   /* a rising zero: it stands still */
    sc_head = (sc_head + 1) % SC_K;                                           /* this frame's trace; the oldest goes */
    for (k = 0; k < SC_N; k++) { int32_t v = (sl[trig + k * 4] + sr[trig + k * 4]) / 1400; sc_hist[sc_head][k] = (int8_t)(v > 40 ? 40 : v < -40 ? -40 : v); }
    for (i = 128u; i < 256u; i++) { int32_t a = sl[i] < 0 ? -sl[i] : sl[i], c = sr[i] < 0 ? -sr[i] : sr[i]; if (a > peak) peak = a; if (c > peak) peak = c; }
    go_head = (go_head + 1u) % 3u;
    for (k = 0; k < GO_N; k++) {                                              /* side to side across, middle up: 45 degrees turned */
        int32_t L = sl[160 + k], R = sr[160 + k];
        go_pt[go_head][k][0] = (int8_t)((R - L) * 26 / (peak * 2)); go_pt[go_head][k][1] = (int8_t)((L + R) * 30 / (peak * 2));
    }
    for (l = 0; l < (int32_t)NLANE; l++) { int32_t p = lane_pk[l]; lane_pk[l] = 0; vis_lane[l] = vis_fall(p, vis_lane[l]); }
    for (k = 0; k < 2; k++) { int32_t p = out_pk[k]; out_pk[k] = 0; vis_out[k] = vis_fall(p, vis_out[k]); }
    for (k = 0; k < 8; k++) b[k] = 0;
    for (i = 0; i < NVOICE; i++) {                                            /* every voice that sounds, by its pitch */
        const voice_t *v = &vc[i];
        int32_t a = v->amp < 0 ? -v->amp : v->amp, band;
        if (v->kind == V_OFF || v->kind >= sizeof KBAND) continue;
        if (v->kind == V_FM) { uint32_t hz = v->inc / 97392u; band = hz < 80u ? 0 : hz < 160u ? 1 : hz < 320u ? 2 : hz < 640u ? 3 : hz < 1280u ? 4 : hz < 2560u ? 5 : hz < 5120u ? 6 : 7; }
        else band = KBAND[v->kind];
        b[band] += a;
        if (band > 0) b[band - 1] += a / 3;
        if (band < 7) b[band + 1] += a / 3;
    }
    for (k = 0; k < 8; k++) vis_band[k] = vis_fall(b[k], vis_band[k]);
    if (!(vis_t & 1u)) {                                                      /* the landscape rolls a row every other frame */
        ls_head = (ls_head + 1) % LS_N;
        for (k = 0; k < 8; k++) { int32_t h = vis_band[k] * 30 / 30000; ls_hist[ls_head][k] = (uint8_t)(h > 30 ? 30 : h); }
    }
    for (k = 0; k < 48; k++) {                                                /* the stars fly out, faster with the tempo */
        int32_t px, py;
        star_z[k] -= 1 + (int32_t)seq_bpm / 50;
        px = star_z[k] > 0 ? star_x[k] * 24 / star_z[k] : 999; py = star_z[k] > 0 ? star_y[k] * 24 / star_z[k] : 999;
        if (star_z[k] <= 2 || px > 27 || px < -27 || py > 34 || py < -34 || star_z[k] > 64) {
            star_x[k] = (int32_t)(vis_rand() % 61u) - 30; star_y[k] = (int32_t)(vis_rand() % 61u) - 30; star_z[k] = 40 + (int32_t)(vis_rand() % 24u);
        }
    }
    for (x = 0; x < FIRE_W; x++)                                              /* the fire: a hot floor, hotter on the drums */
        flame[FIRE_H - 1][x] = (uint8_t)(vis_rand() % 100u < (vis_hit ? 85u : 55u) ? 255 : 40);
    for (y = 0; y < FIRE_H - 1; y++)
        for (x = 0; x < FIRE_W; x++) {
            int32_t s = flame[y + 1][x > 0 ? x - 1 : x] + flame[y + 1][x] + flame[y + 1][x < FIRE_W - 1 ? x + 1 : x] + flame[y + 2 < FIRE_H ? y + 2 : y + 1][x];
            s = (s >> 2) - 2;
            flame[y][x] = (uint8_t)(s < 0 ? 0 : s);
        }
    if (vis_t % 300u == 0u) memset(bobf, 0, sizeof bobf);                     /* every ten seconds a clean sheet */
    for (k = 0; k < 5; k++) {                                                 /* the shadebobs: each adds to what is under it */
        int32_t cx = BOB_N / 2 + vsin(vis_t * (uint32_t)(3 + k) + (uint32_t)k * 170u) * (BOB_N / 2 - 8) / 32768;
        int32_t cy = BOB_N / 2 + vcos(vis_t * (uint32_t)(5 + 2 * k) + (uint32_t)k * 300u) * (BOB_N / 2 - 8) / 32768, dx, dy;
        for (dy = -6; dy <= 6; dy++)
            for (dx = -6; dx <= 6; dx++)
                if (dx * dx + dy * dy <= 36) { uint8_t *b = &bobf[cy + dy][cx + dx]; *b = (uint8_t)(*b + (vis_hit ? 6 : 3)); }   /* it wraps round: the bands */
    }
}

/* where a picture may draw: its view, the screen, the strip, and the cut's side */
static int32_t in_b(int32_t x, int32_t y)                                     /* is (x, y) the incoming picture's already */
{
    switch (tr_type) {
    case TR_BLINDS: return (y % 20) < tr_p * 20 / 256;
    case TR_WIPE: return x + y / 2 + (int32_t)((uint32_t)(y >> 1) * 2654435761u >> 29) < tr_p * 368 / 256;
    case TR_DISSOLVE: return (int32_t)(((uint32_t)(x >> 1) * 73856093u ^ (uint32_t)(y >> 1) * 19349663u) >> 9 & 255u) < tr_p;
    case TR_IRIS: { int32_t dx = x - 120, dy = y - 120, r = tr_p * 172 / 256; return dx * dx + dy * dy < r * r; }
    case TR_DIP: return tr_p >= 128;
    default: return 1;
    }
}
static int32_t vok(int32_t x, int32_t y)
{
    if (x < vx0 || x >= vx0 + vw || y < vy0 || y >= vy0 + vh || x < 0 || x >= 240 || y < cy0 || y >= cy0 + chh) return 0;
    return !tr_on || tr_type == TR_PUSH || in_b(x, y) == tr_side;
}
static void vpix(int32_t x, int32_t y, uint16_t sw) { if (vok(x, y)) cvp[(y - cy0) * 240 + x] = sw; }   /* sw: painted and swapped */
static void vline(int32_t x, int32_t ya, int32_t yb, uint16_t c) { int32_t y; if (ya > yb) { y = ya; ya = yb; yb = y; } for (y = ya; y <= yb; y++) vpix(x, y, c); }
static void vfill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { int32_t i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) vpix(i, j, c); }
static uint16_t mix50(uint16_t a_sw, uint16_t b_sw)                           /* half and half, both swapped */
{
    uint16_t a = SW(a_sw), b = SW(b_sw);
    return SW((uint16_t)(((a & 0xF7DEu) >> 1) + ((b & 0xF7DEu) >> 1)));
}
/* a per-pixel picture: fn gives the colour of (u, v) of W x H; a row is worked out once for vps rows of the screen */
typedef uint16_t (*px_fn)(int32_t u, int32_t v, int32_t W, int32_t H);
static void render_px(px_fn fn)
{
    static uint16_t line[240];
    int32_t W = vw / vps, H = vh / vps, y, ya = vy0 > cy0 ? vy0 : cy0, yb = vy0 + vh < cy0 + chh ? vy0 + vh : cy0 + chh, last = -1;
    int32_t xa = vx0 > 0 ? vx0 : 0, xb = vx0 + vw < 240 ? vx0 + vw : 240, mask = tr_on && tr_type != TR_PUSH;
    for (y = ya; y < yb; y++) {
        int32_t v = (y - vy0) / vps, x, u;
        uint16_t *d = cvp + (y - cy0) * 240;
        if (v != last) { for (u = 0; u < W && u < 240; u++) line[u] = fn(u, v, W, H); last = v; }
        for (x = xa; x < xb; x++) {
            if (mask && in_b(x, y) != tr_side) continue;
            d[x] = line[(x - vx0) / vps];
        }
    }
}
/* a turn about y then x */
static void rot3(int32_t *p, uint32_t ay, uint32_t ax)
{
    int32_t x = p[0], y = p[1], z = p[2], t;
    t = (x * vcos(ay) - z * vsin(ay)) >> 15; z = (x * vsin(ay) + z * vcos(ay)) >> 15; x = t;
    t = (y * vcos(ax) - z * vsin(ax)) >> 15; z = (y * vsin(ax) + z * vcos(ax)) >> 15; y = t;
    p[0] = x; p[1] = y; p[2] = z;
}
static int32_t vsize(void) { return vw < vh ? vw : vh; }                      /* the view's short side */

/* the sound */
static void pic_scope(void)                                                   /* this trace in front, the last ones behind */
{
    int32_t r, k, mid = vy0 + vh * 64 / 100, amp = vh * 30 / 68;
    for (r = SC_K - 1; r >= 0; r--) {
        const int8_t *t = sc_hist[(sc_head - r + SC_K) % SC_K];
        int32_t inset = r * vw / 27, lift = r * vh / 22, w = vw - 2 * inset, prev = 0;
        uint16_t c = vpal[63 - r * 5];
        for (k = 0; k < w; k++) {
            int32_t i = k * (SC_N - 1) / (w > 1 ? w - 1 : 1), y = mid - lift - t[i] * amp * (20 - r) / 1000;
            if (k) vline(vx0 + inset + k, prev, y, c); else vpix(vx0 + inset, y, c);
            prev = y;
        }
    }
}
static void pic_lanes(void)                                                   /* blocks with a lit top and a dark side */
{
    int32_t r, bw = vw / (int32_t)NLANE, dp = bw / 5 + 1;
    for (r = (int32_t)NLANE - 1; r >= 0; r--) {
        int32_t l = LROW[r], h = vis_lane[l] * (vh - 2 * dp) / 16000, bx = vx0 + r * bw, base = vy0 + vh - 1, j;
        uint16_t front = SW(paint(LCOL[l])), top = SW(paint(cscale(LCOL[l], 330))), side = SW(paint(cscale(LCOL[l], 110)));
        if (h > vh - 2 * dp) h = vh - 2 * dp;
        vfill(bx, base - h, bw - dp, h + 1, front);
        for (j = 0; j < dp; j++) { vfill(bx + j + 1, base - h - j - 1, bw - dp, 1, top); vline(bx + bw - dp + j, base - j, base - h - j, side); }
    }
}
static void pic_stereo(void)                                                  /* a goniometer: one sound in the middle stands up */
{
    int32_t f, k, cx = vx0 + vw / 2, cy = vy0 + vh / 2, s = vsize() * 256 / 60, q = s > 300 ? 2 : 1;
    uint16_t axis = SW(paint(C_GRID)), red = SW(paint(RGBC(0xff7a5a)));
    vline(cx, vy0 + 2, vy0 + vh - 3, axis);
    vfill(cx - vw * 4 / 10, cy, vw * 8 / 10, 1, axis);
    for (f = 2; f >= 0; f--) {
        uint16_t c = vpal[63 - f * 18];
        const int8_t (*p)[2] = go_pt[(go_head + 3u - (uint32_t)f) % 3u];
        for (k = 0; k < GO_N; k++) vfill(cx + (p[k][0] * s >> 8), cy - (p[k][1] * s >> 8), q, q, c);
    }
    vfill(vx0, vy0, 3 * q, 3 * q, vis_out[0] > 28000 ? red : axis);
    vfill(vx0 + vw - 3 * q, vy0, 3 * q, 3 * q, vis_out[1] > 28000 ? red : axis);
}
static void pic_spectrum(void)                                                /* rows rolling away, the newest in front */
{
    int32_t r, k, hs = vh * 256 / 68;
    uint16_t bg = SW(paint(C_BG));
    for (r = LS_N - 1; r >= 0; r--) {
        const uint8_t *row = ls_hist[(ls_head - r + LS_N) % LS_N];
        int32_t s = 256 * 10 / (10 + r), w = vw * s >> 8, x0 = vx0 + (vw - w) / 2, base = vy0 + vh - 2 - r * vh * 22 / (68 * LS_N);
        uint16_t c = wpal[63 - r * 3];
        for (k = 0; k < w; k++) {
            int32_t p = k * 7 * 256 / (w > 1 ? w - 1 : 1), i = p >> 8, f = p & 255;
            int32_t h = (row[i] * (256 - f) + row[i < 7 ? i + 1 : 7] * f) >> 8, top = base - ((h * s >> 8) * hs >> 8) - 1;
            vline(x0 + k, top + 1, base, bg);                                 /* what is behind is hidden */
            vpix(x0 + k, top, c);
            if (vps == 1 && hs > 400) vpix(x0 + k, top - 1, c);
        }
    }
}

/* the eye candy */
static void pic_crystal(void)                                                 /* a see-through faceted body, turning */
{
    static const int8_t V[14][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1},
                                    {0, 0, -2}, {0, 0, 2}, {-2, 0, 0}, {2, 0, 0}, {0, -2, 0}, {0, 2, 0}};
    static const uint8_t F[6][5] = {{8, 0, 1, 2, 3}, {9, 5, 4, 7, 6}, {10, 4, 0, 3, 7}, {11, 1, 5, 6, 2}, {12, 4, 5, 1, 0}, {13, 3, 2, 6, 7}};
    int32_t P[14][3], i, f, e, pass, sz = vsize() * (vis_hit ? 13 : 11) / 54, cx = vx0 + vw / 2, cy = vy0 + vh / 2, y0, y1, xa, xb;
    y0 = vy0 > cy0 ? vy0 : cy0; y1 = vy0 + vh < cy0 + chh ? vy0 + vh : cy0 + chh;
    xa = vx0 > 0 ? vx0 : 0; xb = vx0 + vw < 240 ? vx0 + vw - 1 : 239;
    if (y1 <= y0) return;
    for (i = 0; i < 14; i++) {
        int32_t p[3] = {V[i][0] * sz * 256, V[i][1] * sz * 256, V[i][2] * sz * 256}, d;
        if (i >= 8) { p[0] = p[0] * 7 / 10; p[1] = p[1] * 7 / 10; p[2] = p[2] * 7 / 10; }   /* the face's point, out a little */
        rot3(p, vis_t * 7u, vis_t * 5u);
        d = 256 * (sz * 6) / (sz * 6 + (p[2] >> 8));
        P[i][0] = cx + ((p[0] >> 8) * d >> 8); P[i][1] = cy + ((p[1] >> 8) * d >> 8); P[i][2] = p[2];
    }
    for (pass = 0; pass < 2; pass++)                                          /* the far side first, darker; then the near */
        for (f = 0; f < 6; f++)
            for (e = 0; e < 4; e++) {
                const int32_t *a = P[F[f][0]], *b = P[F[f][1 + e]], *c = P[F[f][1 + (e + 1) % 4]];
                int32_t cross = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]), y;
                uint16_t col = (f + e) & 1 ? vpal[pass ? 58 : 26] : vpal[pass ? 40 : 14];
                if ((cross < 0) != (pass == 1)) continue;
                for (y = y0; y < y1; y++) {                                   /* the triangle's span on this row */
                    int32_t xs[3], n = 0, k, lo, hi, xx;
                    const int32_t *v[3] = {a, b, c};
                    for (k = 0; k < 3; k++) {
                        const int32_t *p = v[k], *q = v[(k + 1) % 3];
                        if ((p[1] <= y && q[1] > y) || (q[1] <= y && p[1] > y)) xs[n++] = p[0] + (y - p[1]) * (q[0] - p[0]) / (q[1] - p[1]);
                    }
                    if (n < 2) continue;
                    lo = xs[0] < xs[1] ? xs[0] : xs[1]; hi = xs[0] < xs[1] ? xs[1] : xs[0];
                    if (lo < xa) lo = xa;
                    if (hi > xb) hi = xb;
                    for (xx = lo; xx <= hi; xx++) if (vok(xx, y)) { uint16_t *d = &cvp[(y - cy0) * 240 + xx]; *d = mix50(*d, col); }
                }
            }
}
static uint16_t px_tunnel(int32_t u, int32_t v, int32_t W, int32_t H)
{
    int32_t dx = (u - W / 2) * 54 / (W > 54 ? W : 54) * (W > 54 ? 2 : 1), dy = (v - H / 2) * 54 / (W > 54 ? W : 54) * (W > 54 ? 2 : 1);
    int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, a, z, tex, lit;
    if (ax >= TQ) ax = TQ - 1;
    if (ay >= TQ) ay = TQ - 1;
    a = tq_ang[ay][ax]; z = tq_dep[ay][ax];
    if (dx < 0) a = 128 - a;
    if (dy < 0) a = 256 - a;
    tex = (int32_t)(((uint32_t)a + vis_t) ^ ((uint32_t)z + vis_t * (uint32_t)(2 + seq_bpm / 40))) & 32;   /* unsigned: the frame count wraps cleanly */
    lit = z > 200 ? 0 : 63 - z / 4;
    return vpal[tex ? lit : lit / 3];
}
static void pic_tunnel(void) { render_px(px_tunnel); }
static void pic_dots(void)                                                    /* a ball of dots that becomes a ring and back */
{
    int32_t i, m = (vsin(vis_t * 4u) + 32768) >> 8, cx = vx0 + vw / 2, cy = vy0 + vh / 2, s = vsize() * 256 / 54, q = s > 300 ? 2 : 1;
    if (m > 256) m = 256;
    for (i = 0; i < 96; i++) {
        int32_t p[3], d, k;
        for (k = 0; k < 3; k++) p[k] = (dot_sph[i][k] * (256 - m) + dot_tor[i][k] * m) * (vis_hit ? 5 : 4) / 4;
        rot3(p, vis_t * 6u, vis_t * 3u + 128u);
        d = 256 * 80 / (80 + (p[2] >> 8));
        if (p[2] < 0) vfill(cx + ((p[0] >> 8) * d >> 8) * s / 256, cy + ((p[1] >> 8) * d >> 8) * s / 256, 2 * q, 2 * q, vpal[63]);
        else vfill(cx + ((p[0] >> 8) * d >> 8) * s / 256, cy + ((p[1] >> 8) * d >> 8) * s / 256, q, q, vpal[30]);
    }
}
static uint16_t px_plasma(int32_t u, int32_t v, int32_t W, int32_t H)
{
    uint32_t t = vis_t;
    int32_t uu = u * 54 / W, vv = v * 68 / H;
    int32_t s = vsin((uint32_t)vv * 19u + t * 6u) + vsin((uint32_t)vv * 7u - t * 4u) + vsin((uint32_t)uu * 23u + t * 5u) + vsin((uint32_t)(uu + vv) * 13u + t * 9u);
    return wpal[(((s + 131072) >> 11) + (int32_t)t) & 63];
}
static void pic_plasma(void) { render_px(px_plasma); }
static uint16_t px_twirl(int32_t u, int32_t v, int32_t W, int32_t H)          /* a checker turned and zoomed */
{
    int32_t zm = 200 + (vsin(vis_t * 5u) >> 8) + (vis_hit ? 60 : 0), cs = vcos(vis_t * 4u) * zm >> 15, sn = vsin(vis_t * 4u) * zm >> 15;
    int32_t x = (u - W / 2) * 54 / W, y = (v - H / 2) * 54 / W;
    int32_t tu = (x * cs - y * sn + (int32_t)(vis_t * 300u % 65536u)) >> 8, tv = (x * sn + y * cs) >> 8, c = ((tu ^ tv) & 8) ? 16 + ((tu + tv) & 15) * 3 : 4;
    return vpal[c > 63 ? 63 : c];
}
static void pic_twirl(void) { render_px(px_twirl); }
static void pic_stars(void)
{
    int32_t k, cx = vx0 + vw / 2, cy = vy0 + vh / 2, s = vsize() * 256 / 54, q = s > 300 ? 2 : 1;
    for (k = 0; k < (vw > 100 ? 48 : 24); k++) {               /* full screen: twice as many */
        int32_t sx2 = cx + (star_x[k] * 24 / star_z[k]) * s / 256, sy2 = cy + (star_y[k] * 24 / star_z[k]) * s / 256, sz = star_z[k] < 16 ? 2 * q : q;
        vfill(sx2, sy2, sz, sz, SW(paint(star_z[k] < 24 ? C_CREAM : star_z[k] < 44 ? C_LIGHT : C_DIMG)));
    }
}
static uint16_t px_fire(int32_t u, int32_t v, int32_t W, int32_t H) { return fpal[flame[v * (FIRE_H - 2) / H][u * FIRE_W / W] >> 2]; }
static void pic_fire(void) { render_px(px_fire); }
static uint16_t px_logo(int32_t u, int32_t v, int32_t W, int32_t H)           /* the logo, raster bars where it is dark */
{
    int32_t lx = u * 240 / W, ly = 120 + (v - H / 2) * 240 / W, b, i;                     /* square, the middle of it */
    if (ly < 0 || ly > 239) return vpal[0];
    b = LOGO_PX[(ly * 240 + lx) >> 1]; i = lx & 1 ? b & 15 : b >> 4;
    if (logo_dark >> i & 1) {
        int32_t ph = (int32_t)(((uint32_t)ly * 2u + vis_t * 3u) & 63u), k = ph < 32 ? ph : 63 - ph;
        return wpal[k * 2 * (vis_hit ? 5 : 3) / 5];
    }
    return SW(paint(LOGO_PAL[i]));
}
static void pic_logo(void) { render_px(px_logo); }
/* STATUE: a marble bust (drawn by tools/draw_statue.py) in front of a slow copper sky, a chrome scroller waving past */
static uint16_t px_statue(int32_t u, int32_t v, int32_t W, int32_t H)
{
    int32_t s = W < H ? W : H, lx = (u - (W - s) / 2) * 120 / s, ly = (v - (H - s) / 2) * 120 / s, k, t;
    if (lx >= 0 && lx < 120 && ly >= 0 && ly < 120) {
        int32_t b = STATUE_PX[(ly * 120 + lx) >> 1], i = lx & 1 ? b & 15 : b >> 4;
        if (i) return spal[i];
    }
    k = (v * 40 / H + (int32_t)(vis_t / 3u)) & 63; t = k < 32 ? k : 63 - k;
    return wpal[t * 3 / 4];
}
/* the text runs round the bust's outline (STATUE_PATH), in 3D: three layers of depth under a chrome face */
static void scroller(void)
{
    int32_t sz = vw < vh ? vw : vh, cx = vx0 + vw / 2, cy = vy0 + vh / 2, q = sz > 100 ? 2 : 1, stride = (SCROLL_W + 7) / 8, layer, i, r;
    uint32_t off = vis_t * 2u;
    static const uint32_t DEEP[3] = {0x0a0612u, 0x241430u, 0x46305au};
    for (layer = 3; layer >= 0; layer--) {                                    /* the far layers first, the face last */
        uint16_t deep = layer ? vramp(63, DEEP[3 - layer], DEEP[3 - layer], DEEP[3 - layer]) : 0;
        for (i = 0; i < PATH_N; i++) {
            int32_t col = (int32_t)((off + (uint32_t)i) % SCROLL_W), px = STATUE_PATH[2 * i], py = STATUE_PATH[2 * i + 1], d = isqrt(px * px + py * py);
            if (!d) continue;
            for (r = 0; r < SCROLL_H; r++)
                if (SCROLL_BITS[r * stride + col / 8] & (0x80 >> (col & 7))) {
                    int32_t up = (SCROLL_H - 1 - r) * 8 / 10;                 /* the row's height above the path, outward */
                    int32_t x = cx + (px * 256 + px * 256 * up / d) * sz / (120 * 256) + layer * q, y = cy + (py * 256 + py * 256 * up / d) * sz / (120 * 256) + layer * q;
                    vfill(x, y, q + 1, q + 1, layer ? deep : mpal[r]);   /* a little over: no gaps on the curves */
                }
        }
    }
}
static void pic_statue(void) { render_px(px_statue); scroller(); }
static uint16_t px_bobs(int32_t u, int32_t v, int32_t W, int32_t H) { return hpal[bobf[v * BOB_N / H][u * BOB_N / W] >> 2]; }
static void pic_bobs(void) { render_px(px_bobs); }
static void vlin(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, int32_t thick)   /* a line, through vpix */
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx2 = x0 < x1 ? 1 : -1, sy2 = y0 < y1 ? 1 : -1, e = dx + dy, n = 0;
    for (;;) {
        vpix(x0, y0, c); if (thick) { vpix(x0 + 1, y0, c); vpix(x0, y0 + 1, c); }
        if ((x0 == x1 && y0 == y1) || ++n > 600) break;
        { int32_t e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx2; } if (e2 <= dx) { e += dx; y0 += sy2; } }
    }
}
/* MORPH: a wireframe that turns and wanders over the screen, changing shape every two seconds: a cube with its faces'
 * diagonals, a star, an octahedron, a twisted cube, a ball, a pyramid. All shapes share 14 points (8 corners, 6 face
 * middles) and 36 edges, so each melts into the next */
static void pic_morph(void)
{
    static const int8_t C[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}};
    static const int8_t M[6][3] = {{0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}};
    static const uint8_t E12[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    static const uint8_t F[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7}, {1, 5, 6, 2}, {4, 5, 1, 0}, {3, 2, 6, 7}};
    int32_t P[14][3], S[2][14][3], sh, i, k, f, e, t = (int32_t)(vis_t % 60u), w, sz = vsize() * 256 / 54;
    int32_t cx = vx0 + vw / 2 + vsin(vis_t * 3u) * (vw / 5) / 32768, cy = vy0 + vh / 2 + vsin(vis_t * 4u + 200u) * (vh / 5) / 32768;
    uint32_t ph = vis_t / 60u;
    for (sh = 0; sh < 2; sh++) {                                              /* this shape and the next, Q8, radius 256 */
        uint32_t which = (ph + (uint32_t)sh) % 6u;
        for (i = 0; i < 14; i++) {
            int32_t x = i < 8 ? C[i][0] * 256 : M[i - 8][0] * 256, y = i < 8 ? C[i][1] * 256 : M[i - 8][1] * 256, z = i < 8 ? C[i][2] * 256 : M[i - 8][2] * 256;
            switch (which) {
            case 1: if (i >= 8) { x *= 2; y *= 2; z *= 2; } break;                                   /* a star */
            case 2: if (i < 8) { x = x * 3 / 10; y = y * 3 / 10; z = z * 3 / 10; } else { x = x * 3 / 2; y = y * 3 / 2; z = z * 3 / 2; } break;   /* an octahedron */
            case 3: if (y > 0) { int32_t a = x, b = z; x = (a * 181 - b * 181) >> 8; z = (a * 181 + b * 181) >> 8; } break;   /* twisted */
            case 4: { int32_t d = isqrt(x * x + y * y + z * z); if (d) { x = x * 300 / d; y = y * 300 / d; z = z * 300 / d; } } break;   /* a ball */
            case 5: if (y < 0) { x = x / 8; z = z / 8; y = -300; } break;                         /* a pyramid */
            default: break;                                                                       /* the cube */
            }
            S[sh][i][0] = x; S[sh][i][1] = y; S[sh][i][2] = z;
        }
    }
    w = t < 40 ? 0 : (t - 40) * 256 / 20;                                     /* hold, then melt into the next */
    w = w * w * (768 - 2 * w) >> 16;                                          /* eased */
    for (i = 0; i < 14; i++) {
        int32_t p[3], d;
        for (k = 0; k < 3; k++) p[k] = (S[0][i][k] * (256 - w) + S[1][i][k] * w) >> 8;
        for (k = 0; k < 3; k++) p[k] = p[k] * sz / 256 * (vis_hit ? 15 : 13) / 256;   /* a tile: radius 13 px */
        rot3(p, vis_t * 6u, vis_t * 4u + 100u);
        { int32_t t2 = (p[0] * vcos(vis_t * 2u) - p[1] * vsin(vis_t * 2u)) >> 15; p[1] = (p[0] * vsin(vis_t * 2u) + p[1] * vcos(vis_t * 2u)) >> 15; p[0] = t2; }   /* and about z */
        d = 256 * (sz * 60 / 256) / (sz * 60 / 256 + p[2]);
        P[i][0] = cx + (p[0] * d >> 8); P[i][1] = cy + (p[1] * d >> 8); P[i][2] = p[2];
    }
    for (e = 0; e < 12; e++) {                                                /* far edges dim, near ones bright */
        const int32_t *a = P[E12[e][0]], *b = P[E12[e][1]];
        vlin(a[0], a[1], b[0], b[1], vpal[(a[2] + b[2]) > 0 ? 34 : 63], vw > 100);
    }
    for (f = 0; f < 6; f++)
        for (e = 0; e < 4; e++) {
            const int32_t *a = P[8 + f], *b = P[F[f][e]];
            vlin(a[0], a[1], b[0], b[1], wpal[(a[2] + b[2]) > 0 ? 30 : 56], vw > 100);
        }
}

#define NPIC 13
static const char *const PICN[NPIC] = {"CRYSTAL", "TUNNEL", "DOTS", "PLASMA", "TWIRL", "STARS", "FIRE", "LOGO", "SCOPE", "SPECTRUM", "MORPH", "BOBS", "STATUE"};
static void (*const PICF[NPIC])(void) = {pic_crystal, pic_tunnel, pic_dots, pic_plasma, pic_twirl, pic_stars, pic_fire, pic_logo, pic_scope, pic_spectrum, pic_morph, pic_bobs, pic_statue};
static const uint8_t PIC_CHUNKY[NPIC] = {0, 1, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1};   /* per pixel: drawn in 2 x 2 full screen */
static int32_t pick[3] = {0, 1, 2};

/* on SETUP's knobs: the view is the knob's tile */
static void tile(int32_t x) { vx0 = x + 3; vy0 = VIS_Y; vw = VIS_W; vh = VIS_H; vps = 1; }
static void vis_scope(int32_t x) { tile(x); pic_scope(); }
static void vis_lanes(int32_t x) { tile(x); pic_lanes(); }
static void vis_stereo(int32_t x) { tile(x); pic_stereo(); }
static void vis_spectrum(int32_t x) { tile(x); pic_spectrum(); }
static void vis_s0(int32_t x) { tile(x); PICF[pick[0]](); }
static void vis_s1(int32_t x) { tile(x); PICF[pick[1]](); }
static void vis_s2(int32_t x) { tile(x); PICF[pick[2]](); }
static void t_pick0(int32_t d) { pick[0] = fmodp(pick[0] + (d > 0 ? 1 : -1), NPIC); }
static void t_pick1(int32_t d) { pick[1] = fmodp(pick[1] + (d > 0 ? 1 : -1), NPIC); }
static void t_pick2(int32_t d) { pick[2] = fmodp(pick[2] + (d > 0 ? 1 : -1), NPIC); }
static const char *pic_label(const card_t *C) { return C->draw == vis_s0 ? PICN[pick[0]] : C->draw == vis_s1 ? PICN[pick[1]] : C->draw == vis_s2 ? PICN[pick[2]] : C->name; }
static void v_vis(char *o) { o[0] = 0; }

/* BACK (SETUP): a picture behind the whole screen, on every page, dimmed so all stays clear; the lanes' bands glow over
 * it. CYCLE moves on to the next picture every 4, 8 or 16 bars, with a cut */
static int32_t back_pic = 1, back_dim = 30, back_cyc = 2;                     /* 0 = none, else a picture + 1 (CRYSTAL to start); how bright, %; CYCLE (8 bars) */
static int32_t back_next, back_last = -1;
static uint32_t back_t0, back_len, back_ms0;
static int32_t back_tr, back_type;
static const char *const CYCN[4] = {"OFF", "4 BARS", "8 BARS", "16 BARS"};
static void t_back(int32_t d) { back_pic = fmodp(back_pic + (d > 0 ? 1 : -1), NPIC + 1); back_tr = 0; }
static void v_back(char *o) { s_cat(o, back_pic ? PICN[back_pic - 1] : "OFF"); }
static void t_bdim(int32_t d) { back_dim = clampi(back_dim + d, 10, 60); }
static void v_bdim(char *o) { s_pct(o, back_dim); }
static void t_bcyc(int32_t d) { back_cyc = clampi(back_cyc + (d > 0 ? 1 : -1), 0, 3); }
static void v_bcyc(char *o) { s_cat(o, CYCN[back_cyc]); }
static void vis_back(int32_t x) { tile(x); if (back_pic) PICF[back_pic - 1](); }
static void back_tick(void)                                                   /* the cuts, on the bar */
{
    static const uint8_t KINDS[5] = {TR_BLINDS, TR_WIPE, TR_DISSOLVE, TR_IRIS, TR_PUSH};
    int32_t ev = back_cyc ? 2 << back_cyc : 0, go = 0;                        /* 4, 8, 16 bars */
    uint32_t bar_ms = 240000u / (uint32_t)(seq_bpm > 0 ? seq_bpm : 120);
    if (back_tr && fm1_ms - back_t0 >= back_len) { back_tr = 0; back_pic = back_next; }
    if (!ev || back_tr) return;
    if (seq_playing) { int32_t b = cur_bar(); if (b != back_last && b % ev == 0 && (cur_step() & 15) < 2) { back_last = b; go = 1; } }
    else if (fm1_ms - back_ms0 >= (uint32_t)ev * bar_ms) { back_ms0 = fm1_ms; go = 1; }
    if (!go) return;
    back_next = back_pic % NPIC + 1;
    back_type = KINDS[vis_rand() % 5u];
    back_len = bar_ms / 2u < 400u ? 400u : bar_ms / 2u > 1100u ? 1100u : bar_ms / 2u;
    back_t0 = fm1_ms; back_tr = 1;
}
static void demo_draw_pic(int32_t p, int32_t ox);
static void back_strip(void)                                                  /* the picture in this strip, dimmed */
{
    int32_t n = 240 * chh, i;
    if (back_tr) {
        tr_on = 1; tr_type = back_type; tr_p = (int32_t)((fm1_ms - back_t0) * 256u / (back_len ? back_len : 1u)); if (tr_p > 255) tr_p = 255;
        if (tr_type == TR_PUSH) { int32_t sft = 240 * tr_p * (512 - tr_p) / 65536; demo_draw_pic(back_pic - 1, -sft); demo_draw_pic(back_next - 1, 240 - sft); }
        else { tr_side = 0; demo_draw_pic(back_pic - 1, 0); tr_side = 1; demo_draw_pic(back_next - 1, 0); }
        tr_on = 0;
    } else { tr_on = 0; demo_draw_pic(back_pic - 1, 0); }
    for (i = 0; i < n; i++) {
        uint32_t c = SW(cvp[i]), rr = (c >> 11) * (uint32_t)back_dim / 100u, g = (c >> 5 & 63u) * (uint32_t)back_dim / 100u, b = (c & 31u) * (uint32_t)back_dim / 100u;
        cvp[i] = SW((uint16_t)(rr << 11 | g << 5 | b));
    }
}
static void glow_row(int32_t y, uint16_t c)                                   /* a lane's band added over the picture */
{
    uint32_t pc = paint(c), cr = pc >> 11, cg = pc >> 5 & 63u, cb = pc & 31u;
    int32_t i;
    uint16_t *p;
    if (y < cy0 || y >= cy0 + chh) return;
    p = cvp + (y - cy0) * 240;
    for (i = 0; i < 240; i++) {
        uint32_t d = SW(p[i]), r = (d >> 11) + cr, g = (d >> 5 & 63u) + cg, b = (d & 31u) + cb;
        p[i] = SW((uint16_t)((r > 31u ? 31u : r) << 11 | (g > 63u ? 63u : g) << 5 | (b > 31u ? 31u : b)));
    }
}

/* ---- DEMO (SEL + HOME): the pictures full screen while the music plays, cut on the bar every few bars and with a
 * flash on a drop. PRESETS: the next picture (or the one before), ALGORITHM: how often it cuts. HOME, FX, ARP, GLO
 * and EDIT leave it; PLAY, SEQ, REC, ENV, LFO, SAVE, the knobs and the keys go on working */
static const uint8_t DEMO_EVERY[4] = {4, 8, 16, 0};
static const char *const DEMO_EVN[4] = {"CUTS EVERY 4 BARS", "CUTS EVERY 8 BARS", "CUTS EVERY 16 BARS", "NO CUTS: PRESETS"};
static int32_t demo_on, demo_pic = 1, demo_next, demo_ev = 1, demo_last = -1, demo_drop_bar = -1;
static uint32_t tr_t0, tr_len, demo_ms0, demo_msg_until;
static const char *demo_msg;
static void demo_say(const char *s) { demo_msg = s; demo_msg_until = fm1_ms + 1500u; }
static void demo_cut(int32_t to, int32_t kind)
{
    uint32_t bar_ms = 240000u / (uint32_t)(seq_bpm > 0 ? seq_bpm : 120);
    if (tr_on) demo_pic = demo_next;                                          /* a cut during a cut: the last one is done */
    demo_next = to < 0 ? fmodp(demo_pic + 1 + (int32_t)(vis_rand() % (NPIC - 1)), NPIC) : to;
    tr_type = kind < 0 ? 1 + (int32_t)(vis_rand() % (NTR - 1)) : kind;
    tr_len = tr_type == TR_FLASH ? bar_ms / 2 : bar_ms / 2 < 400u ? 400u : bar_ms / 2 > 1100u ? 1100u : bar_ms / 2;
    tr_t0 = fm1_ms; tr_on = 1; tr_p = 0;
    demo_say(PICN[demo_next]);
}
static void demo_toggle(void)
{
    demo_on = !demo_on; tr_on = 0;
    demo_last = seq_playing ? cur_bar() : -1; demo_ms0 = fm1_ms;
    if (demo_on) demo_say("DEMO: PRESETS, ALGORITHM; HOME LEAVES");
    area_dirty = 1;
}
static void demo_turn(int32_t e, int32_t d)                                   /* PRESETS and ALGORITHM in DEMO */
{
    if (e == ENC_PRESETS) demo_cut(fmodp((tr_on ? demo_next : demo_pic) + (d > 0 ? 1 : -1), NPIC), -1);
    else { demo_ev = fmodp(demo_ev + (d > 0 ? 1 : -1), 4); demo_say(DEMO_EVN[demo_ev]); }
}
static void demo_tick(void)                                                   /* the cuts, in time */
{
    int32_t ev = DEMO_EVERY[demo_ev];
    if (tr_on) { tr_p = (int32_t)((fm1_ms - tr_t0) * 256u / (tr_len ? tr_len : 1u)); if (tr_p >= 256) { tr_on = 0; demo_pic = demo_next; } }
    if (seq_playing) {
        int32_t b = cur_bar();
        arc_t A = arc_at(b);
        if (A.drop && b != demo_drop_bar && (cur_step() & 15) < 2) { demo_drop_bar = b; demo_cut(-1, TR_FLASH); demo_last = b; }
        else if (ev && !tr_on && b != demo_last && b % ev == 0 && (cur_step() & 15) < 2) { demo_last = b; demo_cut(-1, -1); }
    } else if (ev && !tr_on && fm1_ms - demo_ms0 >= (uint32_t)ev * 240000u / (uint32_t)(seq_bpm > 0 ? seq_bpm : 120)) {
        demo_ms0 = fm1_ms; demo_cut(-1, -1);
    }
}
static void demo_draw_pic(int32_t p, int32_t ox)
{
    vx0 = ox; vy0 = 0; vw = 240; vh = 240; vps = PIC_CHUNKY[p] ? 2 : 1;
    PICF[p]();
}
static void draw_demo(void)
{
    int32_t y, k;
    vis_prep();
    demo_tick();
    for (y = 0; y < 240; y += (int32_t)STRIP_H) {
        int32_t h = 240 - y < (int32_t)STRIP_H ? 240 - y : (int32_t)STRIP_H;
        cs_begin(y, h, C_BG);
        if (!tr_on) { tr_side = 0; demo_draw_pic(demo_pic, 0); }
        else if (tr_type == TR_PUSH) {                                        /* the new one pushes the old one out to the left */
            int32_t s = 240 * tr_p * (512 - tr_p) / 65536;                   /* eased: fast, then slow */
            demo_draw_pic(demo_pic, -s); demo_draw_pic(demo_next, 240 - s);
        } else { tr_side = 0; demo_draw_pic(demo_pic, 0); tr_side = 1; demo_draw_pic(demo_next, 0); }
        if (tr_on && (tr_type == TR_FLASH || tr_type == TR_DIP)) {            /* white that fades, or down to black and up */
            int32_t a = tr_type == TR_FLASH ? 256 - tr_p : tr_p < 128 ? tr_p * 2 : (256 - tr_p) * 2, n = 240 * h, i;
            for (i = 0; i < n; i++) {
                uint32_t c = SW(cvp[i]), r = c >> 11, g = c >> 5 & 63u, b = c & 31u;
                if (tr_type == TR_FLASH) { r += (31u - r) * (uint32_t)a >> 8; g += (63u - g) * (uint32_t)a >> 8; b += (31u - b) * (uint32_t)a >> 8; }
                else { r = r * (uint32_t)(256 - a) >> 8; g = g * (uint32_t)(256 - a) >> 8; b = b * (uint32_t)(256 - a) >> 8; }
                cvp[i] = SW((uint16_t)(r << 11 | g << 5 | b));
            }
        }
        if (y == 0 && ((demo_msg && ms_before(demo_msg_until)) || ms_before(toast_until))) {   /* a word on what changed, top left */
            const char *m = ms_before(toast_until) ? toast_s : demo_msg;
            k = tw7(m);
            fill(0, 0, k + 6, 13, C_BG);
            text7(3, 3, m, C_CREAM);
        }
        cs_end();
        platform_poll();
    }
    tr_on = tr_on && tr_p < 256;
}
/* SETUP (hold HOME): the look, the MIDI channels, the defaults */
static int32_t setup_on, setup_row, reset_turns;
static void defaults(void);
static void t_pal(int32_t d) { palette = fmodp(palette + (d > 0 ? 1 : -1), 6); area_dirty = 1; }
static void v_pal(char *o) { s_cat(o, PALN[palette]); }
static void t_scr(int32_t d) { screen_lvl = clampi(screen_lvl + (d > 0 ? 25 : -25), 25, 100); area_dirty = 1; }
static void v_scr(char *o) { s_pct(o, screen_lvl); }
static void t_glow(int32_t d) { glow_on = d > 0; if (glow_on) fm1_glow_all(); else fm1_glow_none(); }
static void v_glow(char *o) { s_cat(o, glow_on ? "GLOW" : "OFF"); }
static void s_glow(char *o) { s_cat(o, "THE KEYS"); }
static void t_ch(int32_t l, int32_t d) { midi_chan[l] = (uint8_t)clampi(midi_chan[l] + (d > 0 ? 1 : -1), 0, 16); }
static void v_ch(char *o, int32_t l) { if (midi_chan[l] > 15u) s_cat(o, "OFF"); else s_int(o, midi_chan[l] + 1); }
static void t_ch0(int32_t d) { t_ch(L_LEAD, d); }
static void t_ch1(int32_t d) { t_ch(L_PAD, d); }
static void t_ch2(int32_t d) { t_ch(L_BASS, d); }
static void t_ch3(int32_t d) { t_ch(L_DRUMS, d); }
static void v_ch0(char *o) { v_ch(o, L_LEAD); }
static void v_ch1(char *o) { v_ch(o, L_PAD); }
static void v_ch2(char *o) { v_ch(o, L_BASS); }
static void v_ch3(char *o) { v_ch(o, L_DRUMS); }
static void t_ch5(int32_t d) { t_ch(L_ARP, d); }
static void v_ch5(char *o) { v_ch(o, L_ARP); }
static void s_ch(char *o) { s_cat(o, "CHANNEL"); }
static void t_reset(int32_t d)                                  /* five clicks to the right: the defaults */
{
    reset_turns = clampi(reset_turns + (d > 0 ? 1 : -1), 0, 5);
    if (reset_turns == 5) { reset_turns = 0; defaults(); toast("DEFAULTS: SAVE TO KEEP"); }
}
static void v_reset(char *o) { if (!reset_turns) s_cat(o, "TURN"); else { o = s_int(o, 5 - reset_turns); s_cat(o, " MORE"); } }
static void s_reset(char *o) { s_cat(o, "5 RIGHT"); }
/* SYSTEM: what the memory has left (the stacks: the most they have ever used, read back from the paint); AUDIO: the
 * audio interrupt's time in microseconds, of the 5805 it has. Read twice a second; any knob on AUDIO starts the worst again */
static sysmem_t sysm;
static uint32_t sys_at, isr_avg_us, isr_sum0, isr_n0;
static void sys_poll(void)
{
    if (sys_at && fm1_ms - sys_at < 500u) return;
    sys_at = fm1_ms ? fm1_ms : 1u;
    sys_mem(&sysm);
    if (isr_n != isr_n0) { isr_avg_us = (isr_us_sum - isr_sum0) / (isr_n - isr_n0); isr_sum0 = isr_us_sum; isr_n0 = isr_n; }
}
/* SETUP's panel (where the lanes are): what Makohai is, and the CPU (the audio's load, its average over half a
 * second) as Tuna's MENU > SYSTEM > INFO and Sill's MENU show it: a row, its value in the theme, the unit small */
static int32_t cpu_shown = -1;
static int32_t cpu_now(void) { sys_poll(); return clampi((int32_t)(isr_avg_us * 100u / 5805u), 0, 100); }
static void draw_setup_info(void)
{
    char t[24], *o;
    int32_t x;
    o = s_cat(t, "MAKOHAI "); s_cat(o, MAKOHAI_VERSION);
    text(6, LANE_Y + 2, t, C_CREAM, 2);
    text7(6, LANE_Y + 29, "TRACKER GROOVES FOR THE FM-1", C_MUTE);
    fill(6, LANE_Y + 43, 228, 1, C_GRID);
    text(6, LANE_Y + 48, "CPU", C_CREAM, 2);
    s_int(t, cpu_shown < 0 ? cpu_now() : cpu_shown);
    x = 234 - tw7("%");
    text7(x, LANE_Y + 60, "%", C_MUTE);
    textr(x - 3, LANE_Y + 48, t, C_CYAN, 2);
    if (shed_count) { o = s_int(t, (int32_t)shed_count); s_cat(o, shed_count == 1u ? " VOICE SHED" : " VOICES SHED"); text7(64, LANE_Y + 60, t, C_DIMG); }   /* the load guard's work */
    text7(6, LANE_Y + 76, "GPL-3.0, ON FELUCCA AND DINGHY", C_DIMG);
}
static void s_kib(char *o, uint32_t b) { o = s_int(o, (int32_t)((b + 512u) / 1024u)); s_cat(o, "K"); }
static void v_free(char *o, uint32_t b) { sys_poll(); if (!sysm.known) s_cat(o, "N/A"); else s_kib(o, b); }
static void t_none(int32_t d) { (void)d; }
static void v_stk(char *o) { sys_poll(); v_free(o, sysm.stack_free); }
static void s_stk(char *o) { if (sysm.known) { o = s_cat(o, "OF "); s_kib(o, sysm.stack_size); } }
static void v_irq(char *o) { sys_poll(); v_free(o, sysm.irq_free); }
static void s_irq(char *o) { if (sysm.known) { o = s_cat(o, "OF "); s_kib(o, sysm.irq_size); } }
static void v_ram(char *o) { sys_poll(); v_free(o, sysm.ram_free); }
static void v_pool(char *o) { sys_poll(); v_free(o, sysm.pool_free); }
static void s_free(char *o) { if (sysm.known) s_cat(o, "FREE"); }
static void t_isr(int32_t d) { (void)d; isr_us_max = 0; voice_peak = 0; }
static void v_vnow(char *o) { s_int(o, voice_now); }
static void v_vpeak(char *o) { s_int(o, voice_peak); }
static void s_vof(char *o) { o = s_cat(o, "OF "); s_int(o, voice_limit); }
static void t_vlim(int32_t d) { voice_limit = clampi(voice_limit + d, 20, 100); }
static void v_vlim(char *o) { s_int(o, voice_limit); }
static void s_vlim(char *o) { s_cat(o, "2 = 1 VOICE"); }
static void v_worst(char *o) { s_int(o, (int32_t)isr_us_max); }
static void v_avg(char *o) { sys_poll(); s_int(o, (int32_t)isr_avg_us); }
static void v_load(char *o) { s_pct(o, (int32_t)(isr_us_max * 100u / 5805u)); }
static void s_msw(char *o) { s_cat(o, "US"); }
static void s_load(char *o) { s_cat(o, "OF 5.8MS"); }
static void v_tr(char *o) { s_cat(o, "TURN"); }
static void s_tr(char *o) { s_cat(o, "WORST"); }
/* SYNC: MIDI clock out and in, notes in, controllers out */
static int32_t clk_in_on = 1, notes_in_on = 1;
static void t_clko(int32_t d) { clk_out_on = d > 0; }
static void v_clko(char *o) { s_cat(o, clk_out_on ? "ON" : "OFF"); }
static void s_clko(char *o) { if (clk_ext) s_cat(o, "CLOCK IN"); else if (clk_out_on) s_cat(o, "24/BEAT"); }
static void t_clki(int32_t d) { clk_in_on = d > 0; }
static void v_clki(char *o) { s_cat(o, clk_in_on ? "ON" : "OFF"); }
static void s_clki(char *o) { if (clk_ext) { o = s_cat(o, "EXT "); s_int(o, seq_bpm); } else if (clk_in_on) s_cat(o, "WAITING"); }
static void t_notin(int32_t d) { notes_in_on = d > 0; }
static void v_notin(char *o) { s_cat(o, notes_in_on ? "ON" : "OFF"); }
static void s_notin(char *o) { if (notes_in_on) s_cat(o, "TO LANE"); }
static void t_cco(int32_t d) { cc_out_on = d > 0; }
static void v_cco(char *o) { s_cat(o, cc_out_on ? "ON" : "OFF"); }
static void s_cco(char *o) { if (cc_out_on) s_cat(o, "SETTINGS"); }
static const char *const GLN[3] = {"OFF", "SOFT", "FULL"};
static void t_glue(int32_t d) { mkm_glue = (uint8_t)clampi(mkm_glue + (d > 0 ? 1 : -1), 0, 2); }
static void v_glue(char *o) { s_cat(o, GLN[mkm_glue % 3u]); }
static void s_glue(char *o) { if (mkm_glue) s_cat(o, "THE MIX"); }
static const srow_t ROW_SETUP[] = {
    {"LOOK", -1, {{"PALETTE", t_pal, v_pal, 0}, {"SCREEN", t_scr, v_scr, 0}, {"LIGHTS", t_glow, v_glow, s_glow}, {"SCOPE", t_none, v_vis, 0, vis_scope}}},
    {"MIDI", -1, {{"LEAD", t_ch0, v_ch0, s_ch}, {"PAD", t_ch1, v_ch1, s_ch}, {"BASS", t_ch2, v_ch2, s_ch}, {"DRUMS", t_ch3, v_ch3, s_ch}}},
    {"MIDI 2", -1, {{"ARP", t_ch5, v_ch5, s_ch}, {"LANES", t_none, v_vis, 0, vis_lanes}, {"STEREO", t_none, v_vis, 0, vis_stereo}, {"SPECTRUM", t_none, v_vis, 0, vis_spectrum}}},
    {"SYNC", -1, {{"CLK OUT", t_clko, v_clko, s_clko}, {"CLK IN", t_clki, v_clki, s_clki}, {"NOTES IN", t_notin, v_notin, s_notin}, {"CC OUT", t_cco, v_cco, s_cco}}},
    {"BACK", -1, {{"PICTURE", t_back, v_back, 0}, {"BRIGHT", t_bdim, v_bdim, 0}, {"CYCLE", t_bcyc, v_bcyc, 0}, {"PREVIEW", t_none, v_vis, 0, vis_back}}},
    {"RESET", -1, {{"DEFAULTS", t_reset, v_reset, s_reset}, {"PICTURE", t_pick0, v_vis, 0, vis_s0}, {"PICTURE", t_pick1, v_vis, 0, vis_s1}, {"PICTURE", t_pick2, v_vis, 0, vis_s2}}},
    {"SYSTEM", -1, {{"STACK", t_none, v_stk, s_stk}, {"IRQ", t_none, v_irq, s_irq}, {"RAM", t_none, v_ram, s_free}, {"POOL", t_none, v_pool, s_free}}},
    {"AUDIO", -1, {{"WORST", t_isr, v_worst, s_msw}, {"AVERAGE", t_isr, v_avg, s_msw}, {"LOAD", t_isr, v_load, s_load}, {"RESET", t_isr, v_tr, s_tr}}},
    {"VOICES", -1, {{"NOW", t_isr, v_vnow, s_vof}, {"PEAK", t_isr, v_vpeak, s_vof}, {"LIMIT", t_vlim, v_vlim, s_vlim}, {"LOAD", t_isr, v_load, s_load}}},
    {"MASTER", -1, {{"GLUE", t_glue, v_glue, s_glue}, {"STEREO", t_none, v_vis, 0, vis_stereo}, {"SPECTRUM", t_none, v_vis, 0, vis_spectrum}, {"LOAD", t_isr, v_load, s_load}}},
};
#define NROWS_OF(a) ((int32_t)(sizeof(a) / sizeof(a[0])))
static int32_t nrows(int32_t g) { return g == G_PLAY ? NROWS_OF(ROW_PLAY) : g == G_SOUND ? NROWS_OF(ROW_SOUND) : g == G_TRK ? NROWS_OF(ROW_TRK) : NROWS_OF(ROW_SONG); }
static const char *row_name(void)
{
    int32_t r = rowi[grp];
    if (setup_on) return ROW_SETUP[setup_row].name;
    return grp == G_PLAY ? ROW_PLAY[r].name : grp == G_SOUND ? ROW_SOUND[r].name : grp == G_TRK ? ROW_TRK[r].name : ROW_SONG[r].name;
}
/* what KNOB c does now, and for which lane (-1: the song) */
static const card_t *knob_card(int32_t c, int32_t *lane)
{
    int32_t r = rowi[grp];
    if (setup_on) { *lane = -1; return &ROW_SETUP[setup_row].c[c]; }
    if (edit_on) { *lane = sel; return &ROW_EDIT[edit_row][c]; }
    if (grp == G_SONG) { *lane = ROW_SONG[r].lane; return &ROW_SONG[r].c[c]; }
    *lane = LROW[win + c];
    return grp == G_PLAY ? &ROW_PLAY[r] : grp == G_SOUND ? &ROW_SOUND[r] : &ROW_TRK[r];
}
static void card_text(const card_t *C, int32_t lane, char *v, char *sb)
{
    int32_t keep = sel;
    v[0] = sb[0] = 0;
    if (!C->name) return;
    if (lane >= 0) sel = lane;
    C->val(v);
    if (C->sub) C->sub(sb);
    sel = keep;
}
static uint16_t knob_col(int32_t c, int32_t lane) { return setup_on ? C_LIGHT : edit_on ? LCOL[sel] : grp == G_SONG ? (lane >= 0 ? LCOL[lane] : GCOL[G_SONG]) : LCOL[lane]; }
static uint16_t head_col(void) { return setup_on ? C_LIGHT : edit_on ? LCOL[sel] : GCOL[grp]; }

/* ---- drawing: the lanes */
static uint32_t pos16;                                      /* the play head, in steps Q16: it wraps after 65536 steps (65 minutes at
                                                              * 125), so it is only ever used as a difference or in its low bits */
static int32_t sx(uint32_t step_q16) { return NOWX + (int32_t)(((int64_t)(int32_t)(step_q16 - pos16) * PPS) >> 16); }
static int rt_on(int32_t l, const ev_t *e) { return fxu[l].retrig > 0 && (int32_t)(e->rv * 100u >> 8) < fxu[l].retrig; }
static void shape(int32_t x, int32_t y, int32_t w, int32_t h, int past, int ghost, int on, uint16_t col)
{
    if (on && seq_playing) fill(x, y - 1, w, h + 2, C_WHITE);
    else if (ghost && !past) outline(x, y, w, h, col);
    else fill(x, y, w, h, past ? cscale(col, 77) : col);
}
static int32_t note_y(int32_t l, int32_t y, int32_t h, int32_t n)
{
    int32_t big = h > 40, yy = y + h - (big ? 6 : 5) - (n - LLO[l]) * (h - (big ? 16 : 9)) / (LHI[l] - LLO[l]);
    if (fxu[l].crush > 0) { int32_t q = 1 + fxu[l].crush * 5 / 100; yy = (yy + q / 2) / q * q; }
    return yy;
}
static int fx_on(int32_t l) { return fx[l].filt || fx[l].wob || fx[l].drive || fx[l].bright != 25 || fx[l].slide || fx[l].retrig || fx[l].crush || fx[l].echo; }
/* one lane at y, h high, into the current strip (it clips); big: a channel's own view */
static void draw_lane(int32_t l, int32_t y, int32_t h, int big)
{
    int32_t r, b, b0, b1, prev_y = -1000, flash = (int32_t)(fm1_ms - lane_hit_ms[l]) < 110 && seq_playing;
    int32_t nh = big ? 5 : 3, hh = big ? 9 : 5;                     /* note and hit heights */
    uint16_t col = LCOL[l];
    const bar_t *Bc = bar_get(cur_bar());
    if (y >= cy0 + chh || y + h + GAP <= cy0) return;
    for (r = 0; r < h; r++) {                                       /* the copper bar */
        int32_t a = (big ? 44 : l == sel ? 48 : 22) + flash * 56, tri = 256 - (r > h / 2 ? r - h / 2 : h / 2 - r) * 256 / (h / 2);
        if (back_now) glow_row(y + r, cscale(col, (a * tri >> 8) * 2 / 3)); else fill(0, y + r, 240, 1, cscale(col, a * tri >> 8));
    }
    b0 = cur_step() / 16 - 1; if (b0 < 0) b0 = 0;                  /* the bars from the step count, which does not wrap */
    b1 = (cur_step() + (240 - NOWX) / PPS) / 16 + 1;
    for (b = b0; b <= b1; b++) {                                    /* bar and phrase lines */
        int32_t x = sx((uint32_t)b * 16u << 16);
        if (b == launch_bar) { int32_t k; for (k = 0; k < h; k += 4) fill(x, y + k, 1, 2, C_WHITE); }
        else fill(x, y, 1, h, cscale(RGBC(0x9fb3b0), b % 4 == 0 ? 82 : 31));
    }
    for (b = b0; b <= b1; b++) {
        const bar_t *B = bar_get(b);
        uint32_t i;
        int ghost;
        if (!B) continue;
        ghost = l != L_SFX && B->prof[l] != ln[l].prof && !B->user[l];
        for (i = 0; i < B->cnt[l]; i++) {
            const ev_t *e = &B->ev[l][i];
            int32_t x = sx(((uint32_t)b * 16u + e->st) << 16), rt = rt_on(l, e), k;
            if (x > 240 || x < -64) continue;
            if (HITS(l)) {
                int32_t kind = e->note[0], row, rows, w, yy, len = 0;
                if (l == L_DRUMS) { rows = 3; row = kind == DK_SNARE || kind == DK_CLAP || kind == DK_RIM ? 1 : kind == DK_HAT || kind == DK_CRASH || kind == DK_OHAT ? 2 : 0; w = kind == DK_KETTLE || kind == DK_CRASH || kind == DK_TOM ? 6 : kind == DK_OHAT || kind == DK_CLAP ? 4 : kind == DK_RIM ? 2 : 3; }
                else { rows = NSX; row = kind; w = 3; if (SX_LONG(kind)) len = e->len * PPS - 1; }
                yy = y + h - 4 - hh - row * (h - 6 - hh) / (rows - 1);
                if (len) {                                          /* the long sfx: a band; the riser grows */
                    int32_t past = x + len < NOWX;
                    if (kind == SX_RISER) { for (k = 0; k < len; k += 2) { int32_t g = 1 + k * hh / len; fill(x + k, yy + hh - g, 2, g, past ? cscale(col, 77) : col); } }
                    else if (kind == SX_CRACKLE) { for (k = 0; k < len; k += 3) fill(x + k, yy + (int32_t)((k * 7) % (hh > 1 ? hh : 1)), 1, 2, past ? cscale(col, 77) : col); }
                    else fill(x, yy + hh / 3, len, hh - hh / 3, past ? cscale(col, 60) : cscale(col, 170));
                    continue;
                }
                if (fx[l].echo > 0) for (k = 1; k <= 2; k++) outline(x + k * 3 * PPS, yy, w, hh, cscale(col, k == 1 ? fx[l].echo * 140 / 100 : fx[l].echo * fx[l].echo * 90 / 10000));
                if (rt) for (k = 0; k < fx[l].rtg_rate; k++) { int32_t sw = PPS / fx[l].rtg_rate; shape(x + k * sw, yy, sw > 1 ? sw - 1 : 1, hh, x + k * sw < NOWX, ghost, 0, col); }
                else shape(x, yy, w, hh, x + w < NOWX, ghost, x <= NOWX && x + w + 3 > NOWX, col);
            } else {
                int32_t w = e->len * PPS - 1, nn;
                if (w < 2) w = 2;
                for (nn = 0; nn < e->n; nn++) {
                    int32_t yy = note_y(l, y, h, e->note[nn]), on = x <= NOWX && x + w > NOWX;
                    if (fx[l].echo > 0) for (k = 1; k <= 2; k++) outline(x + k * 3 * PPS, yy, w < 3 * PPS ? w : 3 * PPS, nh, cscale(col, k == 1 ? fx[l].echo * 140 / 100 : fx[l].echo * fx[l].echo * 90 / 10000));
                    if (e->flags & EV_ARP) { for (k = 0; k < w; k += 3) shape(x + k, yy, 2, nh, x + k + 2 < NOWX, ghost, on, col); }
                    else if (rt) { int32_t sw = PPS / fx[l].rtg_rate; if (sw < 1) sw = 1; for (k = 0; k < w; k += sw) shape(x + k, yy, sw > 1 ? sw - 1 : 1, nh, x + k < NOWX, ghost, on, col); }
                    else shape(x, yy, w, nh, x + w < NOWX, ghost, on, col);
                    if (nn == 0 && !(e->flags & EV_ARP)) {
                        if (fx[l].slide > 0 && prev_y > -1000 && (prev_y - yy > 1 || yy - prev_y > 1)) {
                            int32_t gl = fx[l].slide * 132 * PPS / (int32_t)(seq_step_len_q8 >> 8);   /* up to 0.3 s */
                            if (gl > w) gl = w;
                            line(x, prev_y + nh / 2, x + gl, yy + nh / 2, x < NOWX ? cscale(col, 77) : col);
                        }
                        prev_y = yy;
                    }
                }
            }
        }
    }
    if (fx[l].filt != 0 || fx[l].wob > 0) {                         /* the filter: shade what it removes */
        int32_t f = fx[l].filt, lp = f <= 0, note16 = f < 0 ? 130 * 16 + f * 95 * 16 / 100 : f > 0 ? 16 * 16 + f * 88 * 16 / 100 : 82 * 16, yc, lo, hi;
        if (fx[l].wob > 0 && seq_playing) note16 += (SIN[wob_ph[l] >> 22] * (24 * 16)) >> 15;
        lo = HITS(l) ? 30 : LLO[l]; hi = HITS(l) ? 120 : LHI[l];
        yc = y + h - 6 - ((note16 >> 4) - lo) * (h - 16) / (hi - lo);
        if (yc < y) yc = y;
        if (yc > y + h) yc = y + h;
        if (lp) darken(0, y, 240, yc - y, 97); else darken(0, yc, 240, y + h - yc, 97);
        fill(0, yc - fx[l].res / 50, 240, 1 + fx[l].res / 50, cscale(col, 115 + fx[l].res * 140 / 100));
        if (big) { int32_t ty = clampi(lp ? yc + 3 : yc - 13, y + 2, y + h - 12); fill(213, ty - 2, 20, 14, C_BG); text(215, ty, lp ? "LP" : "HP", col, 1); }
    }
    if (Bc && Bc->muted[l]) darken(0, y, NOWX, h, 140);
    if (ln[l].mute || form_gone(l, cur_bar())) darken(0, y, 240, h, 90);   /* ENV, END: faded out */
    if (!big) {                                                     /* the overview: the name; locked: inverted */
        int lock = ln[l].lock && l != L_SFX;
        fill(2, y + (h - 14) / 2, tw(LNAME[l], 1) + 5, 14, lock ? C_CREAM : C_BG);
        text(4, y + (h - 14) / 2 + 2, LNAME[l], lock ? C_BG : ln[l].mute ? cscale(col, 90) : col, 1);
        if (l == sel) fill(0, y, 2, h, C_WHITE);                   /* the lane the buttons and keys act on */
    } else {
    fill(1, y + 1, tw(LNAME[l], 1) + 5, 14, C_BG);                 /* the label: name */
    text(3, y + 3, LNAME[l], col, 1);
    {                                                               /* profile, USR or the sfx sound; locked: inverted */
        char t[4] = {PROF[ln[l].prof].name[0], PROF[ln[l].prof].name[1], PROF[ln[l].prof].name[2], 0};
        const char *tag = ln[l].mute ? "OFF" : ln[l].up.on ? "USR" : l == L_SFX ? (fx[l].inst < 0 ? "AUT" : SXNAME[fx[l].inst]) : t;
        char t3[4] = {tag[0], tag[1], tag[2], 0};
        int lock = ln[l].lock && l != L_SFX;
        fill(1, y + 15, 27, 14, lock ? C_CREAM : C_BG);
        text(3, y + 17, t3, lock ? C_BG : ln[l].up.on ? C_CREAM : C_MUTE, 1);
        if (fx_on(l)) { fill(30, y + 15, 19, 14, col); text(32, y + 17, "FX", C_BG, 1); }
    }
    }
    if (!ln[l].lock && LORDER[l] < blend && target != ln[l].prof) fill(236, y + 2, 2, h - 4, C_WHITE);
    fill(NOWX, y, 1, h + GAP, cscale(C_WHITE, 218));                /* now */
    if (big || l == 0) { fill(NOWX - 3, y, 7, 1, C_WHITE); fill(NOWX - 2, y + 1, 5, 1, C_WHITE); fill(NOWX - 1, y + 2, 3, 1, C_WHITE); }
}

/* ---- drawing: EDIT (a step grid), the chords (SONG KEY) and the arc (SONG ARC), in strips over the lane area */
static void draw_edit_area(void)
{
    const upat_t *U = &ln[sel].up;
    const ubar_t *P = &ubar[sel][cursor >> 4];
    int32_t n = 16, x0 = 16, cwq = (220 << 8) / n, top = pan_y + 14, h = pan_h - 26, hits = HITS(sel), cs = cursor & 15, pb;
    {                                                               /* the band: the page, and a map of the part's bars */
        int32_t i2, cb = cursor >> 4, first = cb - 22, mx = 96, pbar = cur_bar();
        text7(2, pan_y + 3, EDIT_PAGE[edit_row % 5], LCOL[sel]);
        for (i2 = 0; i2 < 5; i2++) fill(54 + i2 * 6, pan_y + 5, 4, 4, i2 == edit_row ? LCOL[sel] : RGBC(0x2d4040));
        if (rec_on) { fill(86, pan_y + 2, 9, 9, (fm1_ms / 300u) % 2u ? RGBC(0xff3030) : RGBC(0x801818)); }
        if (first < 0) first = 0;
        for (i2 = 0; i2 < 46; i2++) {
            int32_t b = first + i2, x = mx + i2 * 3;
            uint16_t c;
            if (b > U->bars || b >= MAXB) break;
            c = b == U->bars ? RGBC(0x1b2928) : ubar_empty(sel, b) ? RGBC(0x2d4040) : cscale(LCOL[sel], 150);
            if (b == cb) c = C_WHITE;
            fill(x, pan_y + 3, 2, 7, c);
            if (seq_playing && b == (pbar < U->bars ? pbar : U->after == AF_LOOP ? pbar % (U->bars ? U->bars : 1) : -1)) fill(x, pan_y + 11, 2, 2, C_CYAN);
        }
    }
    int32_t rows = sel == L_DRUMS ? NDK : sel == L_SFX ? NSX : 18, rh = h / rows, i, s;
    uint16_t col = LCOL[sel];
#define CX(s) (x0 + (((s) * cwq) >> 8))
    for (i = 0; i < rows; i++) {
        int32_t yy = top + i * rh, k = 14 - i - 3, strong = hits || fmodp(k, 7) == 0;
        char t[3] = {0, 0, 0};
        fill(x0, yy, 236 - x0, rh - 1, strong ? C_GRID : RGBC(0x0a1414));
        if (sel == L_DRUMS) t[0] = DKN[i][0]; else if (sel == L_SFX) t[0] = SXNAME[i][0]; else t[0] = (char)('1' + fmodp(k, 7));
        if (strong) textc(8, yy + (rh - 10) / 2, t, col, 1);
    }
    for (s = 0; s <= n; s++) fill(CX(s), top, 1, h, s % 16 == 0 ? RGBC(0x9fb3b0) : s % 4 == 0 ? RGBC(0x3b5150) : RGBC(0x1b2928));
    fill(CX(cs), top, CX(cs + 1) - CX(cs), h, RGBC(0x2a3a3a));
    outline(CX(cs), top, CX(cs + (hits ? 1 : entry_len) > n ? n : cs + (hits ? 1 : entry_len)) - CX(cs) + 1, h, C_WHITE);
    for (s = 0; s < n; s++) {
        if (hits) { for (i = 0; i < rows; i++) if (P->kinds[s] >> i & 1u) fill(CX(s) + 1, top + i * rh + 2, CX(s + 1) - CX(s) - 2, rh - 5, col); }
        else if (P->n.k[s] != EMPTY) {
            i = 14 - P->n.k[s] - 3;
            if (i >= 0 && i < rows) fill(CX(s) + 1, top + i * rh + 2, CX(s + (P->n.len[s] > n - s ? n - s : P->n.len[s])) - CX(s) - 2, rh - 4, col);
        }
    }
    for (s = 0; s < n; s++) {                                       /* the effect column, under the grid */
        uint8_t f = P->fx[s];
        char t[2] = {0, 0};
        if (!(f >> 4)) continue;
        t[0] = FXN[(f >> 4) % NFX][0];
        text7(CX(s) + 2, top + h + 2, t, s == cs ? C_WHITE : cscale(col, 200));
    }
    if ((cursor >> 4) >= U->bars) { fill(46, top + h / 2 - 9, 160, 18, C_BG); textc(126, top + h / 2 - 5, "NEW BAR: WRITE TO ADD", C_MUTE, 1); }
    pb = cur_bar();                                                 /* the bar playing, if it is this one of yours */
    pb = pb < U->bars ? pb : U->after == AF_LOOP ? pb % (U->bars ? U->bars : 1) : -1;
    if (seq_playing && U->on && pb == (cursor >> 4)) fill(CX((int32_t)((pos16 >> 16) % (uint32_t)n)) + (int32_t)(((pos16 & 0xFFFFu) * (uint32_t)(cwq >> 8)) >> 16), top, 1, h, C_CYAN);
#undef CX
}
static void draw_song_area(void)
{
    char t[48];
    int32_t auto_ = prog_sel == 0, i, n, cur, per, bw, y0 = pan_y;
    int32_t roots[8]; int8_t tones[8][3];
    text(6, y0 + 8, NN[key], C_CYAN, 2);
    t[0] = 0;
    if (auto_) { char *o = s_cat(t, "PROFILE "); s_cat(o, PROF[ln[L_BASS].prof].name); } else s_cat(t, SCALES[scale_sel].name);
    text(48, y0 + 6, t, C_CREAM, 1);
    t[0] = 0;
    if (auto_) s_cat(t, "ITS OWN CHORDS"); else { char *o = s_int(t, bpc); s_cat(o, bpc == 1 ? " BAR A CHORD" : " BARS A CHORD"); }
    text(48, y0 + 20, t, C_MUTE, 1);
    if (auto_) { const prof_t *P = &PROF[ln[L_BASS].prof]; n = 8; for (i = 0; i < 8; i++) { int32_t q = P->prog[i][1], k; roots[i] = P->prog[i][0]; for (k = 0; k < 3; k++) tones[i][k] = k < QUAL_N[q] ? QUAL[q][k] : 0; if (QUAL_N[q] == 2) tones[i][2] = 7, tones[i][1] = 7; } }
    else { const int8_t *P = prog_of(prog_sel - 1); n = 4; for (i = 0; i < 4; i++) chord_of(scale_sel, P[i], &roots[i], tones[i]); }
    cur = auto_ ? prof_chord(&PROF[ln[L_BASS].prof], cur_bar()) : (cur_bar() / bpc) % n;
    per = n > 4 ? 4 : n; bw = (232 - (per - 1) * 4) / per;
    for (i = 0; i < n; i++) {                               /* the chords; the one playing lit */
        int32_t big = n <= 4, hh = big ? 40 : 24, x = 4 + (i % per) * (bw + 4), yy = y0 + 38 + (i / per) * (hh + 2), on = seq_playing && i == cur;
        char *o = t;
        o = s_cat(o, NN[(key + roots[i]) % 12]);
        s_cat(o, tones[i][1] == 7 ? "5" : tones[i][2] == 6 ? "dim" : tones[i][2] == 8 ? "+" : tones[i][1] == 3 ? "m" : "");
        fill(x, yy, bw, hh, on ? C_CYAN : RGBC(0x1b2928));
        textc(x + bw / 2, yy + (big ? 7 : 7), t, on ? C_BG : C_CREAM, 1);
        if (big) { numeral(t, roots[i], tones[i]); textc(x + bw / 2, yy + 23, t, on ? C_BG : C_MUTE, 1); }
    }
}
/* the arc: the energy over the coming bars, the phases in colour */
static const uint16_t MODEC[5] = {RGBC(0x5d7370), RGBC(0x3fe0e0), C_WHITE, RGBC(0xffb04a), RGBC(0xb49bff)};
static void draw_arc_area(void)
{
    int32_t b, cb = cur_bar(), base = pan_y + pan_h - 20;
    static const char *const MN[5] = {"OFF", "BUILD", "BREAK", "PEAK", "DOWN"};
    int32_t m;
    if (!arc_on) { textc(120, pan_y + 30, "THE ARC IS OFF", C_MUTE, 1); textc(120, pan_y + 48, "KNOB 1 TURNS IT ON", C_DIMG, 1); return; }
    for (b = 0; b < 58; b++) {
        arc_t A = arc_at(cb + b);
        int32_t hgt = 2 + A.e * (pan_h - 30) / 256;
        fill(4 + b * 4, base - hgt, 3, hgt, b ? MODEC[A.mode] : C_WHITE);
    }
    for (m = 1; m < 5; m++) { fill(8 + (m - 1) * 58, base + 7, 8, 8, MODEC[m]); text(20 + (m - 1) * 58, base + 6, MN[m], C_MUTE, 1); }
}

/* ---- header, title, knobs */
static void draw_header(void)
{
    char t[40], wh[24];
    int32_t cb = cur_bar(), cw, i, x;
    uint16_t hc = head_col();
    wh[0] = 0;
    if (setup_on) s_cat(wh, "SETUP");
    else if (edit_on) { char *o = s_cat(wh, "EDIT "); s_cat(o, LNAME[sel]); } else s_cat(wh, GNAME[grp]);
    cw = tw(wh, 1) + 6;
    cs_begin(0, HEAD_H + 2, C_BG);
    fill(0, 0, cw, 15, hc);
    text(3, 3, wh, C_BG, 1);

    t[0] = 0;
    if (debug_on) { char *o = s_cat(t, "ISR "); o = s_int(o, (int32_t)isr_us_max); s_cat(o, "US"); }
    else { char *o = s_int(t, seq_bpm); s_cat(o, " BPM"); }
    x = 238 - tw(t, 1);
    text(x, 3, t, debug_on ? C_WHITE : C_CREAM, 1);
    if (cw + 6 + tw(PSHORT[ln[L_BASS].prof], 1) < x - 54) text(cw + 6, 3, PSHORT[ln[L_BASS].prof], C_MUTE, 1);   /* the style playing */
    for (i = 0; i < 4; i++) {                                       /* the bar in the phrase */
        int32_t on = seq_playing && cb % 4 == i;
        fill(x - 50 + i * 11, 4, 9, 9, on ? hc : seq_playing && cb % 4 > i ? cscale(hc, 90) : RGBC(0x1d2b2b));
    }
    fill(0, HEAD_H, 240, 1, cscale(hc, 90));
    cs_end();
}
/* the status at the title's right: what is about to happen, else what holds the lane */
static uint16_t status(char *o)
{
    int32_t cb = cur_bar();
    arc_t A = arc_at(cb);
    *o = 0;
    if (launch_bar >= 0) { int32_t left = launch_bar - cb; o = s_cat(o, "LAUNCH "); s_int(o, left < 0 ? 0 : left); return (pos16 >> 17) % 2 ? C_WHITE : C_CYAN; }
    if (A.mode == A_BREAK || arc_at(cb + 1).mode == A_BREAK) {
        arc_t N = A.mode == A_BREAK ? A : arc_at(cb + 1);
        if (N.until >= 0) { o = s_cat(o, "DROP IN "); s_int(o, N.until - cb); } else s_cat(o, "LET GO: DROP");
        return (pos16 >> 17) % 2 ? C_WHITE : RGBC(0xffb04a);
    }
    { const char *f = seq_playing ? form_name(cb) : 0; if (f) { s_cat(o, f); return RGBC(0xffb04a); } }
    if (ln[sel].mute) { o = s_cat(o, LNAME[sel]); s_cat(o, " OFF"); return C_CREAM; }
    if (ln[sel].lock && sel != L_SFX) { o = s_cat(o, LNAME[sel]); s_cat(o, " LOCK"); return C_CREAM; }
    if (target != ln[L_BASS].prof || blend) { o = s_cat(o, "NEXT "); s_cat(o, PSHORT[target]); return blend ? C_CYAN : C_DIMG; }
    if (kb_oct) { o = s_cat(o, "KEYS "); s_sign(o, kb_oct); return C_MUTE; }
    return C_MUTE;
}
static uint32_t title_hash;
static void draw_title(int force)
{
    char st[24];
    const char *name = row_name();
    uint16_t sc = status(st);
    int32_t n = setup_on ? NROWS_OF(ROW_SETUP) : nrows(grp), i, toast_on = ms_before(toast_until);
    uint32_t h = 2166136261u;
    for (i = 0; st[i]; i++) h = (h ^ (uint8_t)st[i]) * 16777619u;
    for (i = 0; toast_on && toast_s[i]; i++) h = (h ^ (uint8_t)toast_s[i]) * 16777619u;
    h ^= (uint32_t)(grp * 977 + rowi[grp] * 31 + toast_on * 7 + setup_on * 4099 + setup_row * 13) + sc;
    if (!force && h == title_hash) return;
    title_hash = h;
    cs_begin(TITLE_Y, TITLE_H, C_BG);
    if (toast_on) { fill(0, TITLE_Y + 4, 240, 26, C_FOOT);
        if (tw(toast_s, 1) <= 236) textc(120, TITLE_Y + 12, toast_s, C_WHITE, 1);
        else text7(120 - tw7(toast_s) / 2, TITLE_Y + 12, toast_s, C_WHITE); }   /* (31..34 characters: closer together) */
    else {
        text(4, TITLE_Y + 8, name, C_CREAM, 2);
        for (i = 0; i < n; i++) fill(236 - (n - i) * 7 + 2, TITLE_Y + 6, 5, 5, i == (setup_on ? setup_row : rowi[grp]) ? head_col() : RGBC(0x2d4040));
        textr(238, TITLE_Y + 18, st, sc, 1);
    }
    cs_end();
}
/* KNOB 1..4: per column the lane (or the setting's name), the value large, a bar for a share, a word under it */
static uint32_t knobs_hash;
static void draw_knobs(int force)
{
    int32_t c, k, pics = 0;
    uint32_t h = 2166136261u;
    char v[4][24], sb[4][24];
    for (c = 0; c < 4; c++) {
        int32_t lane; uint32_t i;
        const card_t *C = knob_card(c, &lane);
        card_text(C, lane, v[c], sb[c]);
        if (C->name && C->draw) pics = 1;
        for (i = 0; v[c][i]; i++) h = (h ^ (uint8_t)v[c][i]) * 16777619u;
        for (i = 0; sb[c][i]; i++) h = (h ^ (uint8_t)sb[c][i]) * 16777619u;
        h = (h ^ (uint32_t)(uintptr_t)C ^ (uint32_t)(lane >= 0 ? ln[lane].mute : 0) << 3) * 16777619u;
    }
    h ^= (uint32_t)(last_enc * 131 + (fm1_ms - last_enc_ms < 1500u) + sel * 7919 + win * 104729 + grp * 31 + edit_on * 101 + setup_on * 3001 + setup_row * 17);
    if (pics) { vis_prep(); h ^= vis_t * 2654435761u; }                /* a picture moves: every frame */
    if (!force && h == knobs_hash) return;
    knobs_hash = h;
    for (k = 0; k < 2; k++) {
        cs_begin(KNOB_Y + k * (KNOB_H / 2), KNOB_H / 2, C_BG);
        fill(0, KNOB_Y, 240, 1, C_GRID);
        for (c = 0; c < 4; c++) {
            int32_t lane, x = c * COL_W, cx = x + COL_W / 2, hot = last_enc == c + 2 && fm1_ms - last_enc_ms < 1500u, n, pct = -1, big, i, off;
            const card_t *C = knob_card(c, &lane);
            const char *label;
            uint16_t col = knob_col(c, lane);
            char *val = v[c];
            if (c) fill(x, KNOB_Y + 1, 1, KNOB_H - 1, C_GRID);
            if (!C->name) continue;
            off = !edit_on && lane >= 0 && ln[lane].mute;
            if (grp != G_SONG && !edit_on && !setup_on ? lane == sel : hot) fill(x + 1, KNOB_Y + 1, COL_W - 1, KNOB_H - 1, cscale(col, 40));
            fill(x + 4, KNOB_Y + 1, COL_W - 7, 2, hot ? C_WHITE : cscale(col, off ? 70 : 150));
            label = grp != G_SONG && !edit_on && !setup_on ? LNAME[lane] : C->draw ? pic_label(C) : C->name;
            if (tw(label, 1) <= COL_W - 2) textc(cx, KNOB_Y + 8, label, off ? cscale(col, 100) : col, 1);
            else text7(cx - tw7(label) / 2, KNOB_Y + 8, label, col);
            if (C->draw) { C->draw(x); continue; }
            for (n = 0; val[n]; n++) ;
            if (n && val[n - 1] == '%') {                           /* a share: the number large, the bar */
                val[--n] = 0;
                for (pct = 0, i = 0; i < n; i++) if (val[i] >= '0' && val[i] <= '9') pct = pct * 10 + val[i] - '0';
            }
            if (val[0] == '-' && val[1] == '-') { textc(cx, KNOB_Y + 34, "-", C_DIMG, 2); continue; }    /* not for this lane */
            /* large: short numbers and note names; every word in the small font, so words never jump in size */
            big = n <= 3 && ((val[0] >= '0' && val[0] <= '9') || ((val[0] == '-' || val[0] == '+') && val[1] >= '0' && val[1] <= '9')
                             || (val[0] >= 'A' && val[0] <= 'G' && (n == 1 || (n == 2 && val[1] == '#'))));
            if (big) textc(cx, KNOB_Y + 30, val, hot ? C_WHITE : C_CREAM, 2);
            else { if (n > 8) val[8] = 0; text7(cx - tw7(val) / 2, KNOB_Y + 35, val, hot ? C_WHITE : C_CREAM); }
            if (pct >= 0) { fill(x + 6, KNOB_Y + 60, COL_W - 12, 4, C_GRID); fill(x + 6, KNOB_Y + 60, (COL_W - 12) * clampi(pct, 0, 100) / 100, 4, col); }
            if (off) { sb[c][0] = 0; s_cat(sb[c], "OFF"); }
            if (sb[c][0]) { if (tw7(sb[c]) > COL_W - 2) sb[c][8] = 0; text7(cx - tw7(sb[c]) / 2, KNOB_Y + 72, sb[c], off ? C_CREAM : C_MUTE); }
        }
        cs_end();
        if (pics) platform_poll();
    }
}

/* ---- the frame: the header, the title, the lanes (or the grid, the chords, the arc) in strips, the knobs */
static uint32_t frames, fps_t0, fps;
static uint32_t last_drawn_pos = 0xFFFFFFFFu;
static void draw_frame(int force)
{
    int32_t l, k, ns, y0, h0, view = edit_on ? 1 : setup_on ? 0 : grp == G_SONG && rowi[G_SONG] == SR_KEY ? 2 : grp == G_SONG && rowi[G_SONG] == SR_ARC ? 3 : 0;
    pos16 = (uint32_t)cur_step() * 65536u + (seq_playing ? (uint32_t)vis_frac : 0u);
    if (demo_on) { back_now = 0; draw_demo(); last_drawn_pos = 0xFFFFFFFFu; area_dirty = 0; return; }   /* DEMO: the whole screen */
    back_now = back_pic != 0;
    if (back_now) { vis_prep(); back_tick(); force = 1; }                    /* a picture behind it all: every frame, all of it */
    draw_knobs(force);
    if (!edit_on) draw_title(force);
    if (!force && pos16 == last_drawn_pos && !area_dirty && !seq_playing) return;
    last_drawn_pos = pos16;
    draw_header();
    platform_poll();
    if (edit_on) { pan_y = TITLE_Y; pan_h = KNOB_Y - TITLE_Y; ns = 3; }        /* the grid takes the title's place too */
    else { pan_y = LANE_Y; pan_h = LANES_H; ns = 2; }
    for (k = 0; k < ns; k++) {
        y0 = pan_y + k * pan_h / ns; h0 = pan_y + (k + 1) * pan_h / ns - y0;
        cs_begin(y0, h0, C_BG);
        if (view == 1) draw_edit_area();
        else if (view == 2) draw_song_area();
        else if (view == 3) draw_arc_area();
        else if (setup_on) draw_setup_info();                             /* SETUP: what it is, the CPU */
        else for (l = 0; l < (int32_t)NLANE; l++) draw_lane(LROW[l], LANE_Y + l * (LH + GAP), LH, 0);
        cs_end();
        platform_poll();
    }
    area_dirty = 0;
    frames++;
    if (fm1_ms - fps_t0 >= 1000u) { fps = frames; frames = 0; fps_t0 = fm1_ms; }
}

/* ---- saving: settings (256 B) and patterns (their own sector), only while stopped (an erase stalls the sound) */
typedef struct {
    uint8_t ver, key, scale, prog, bpc, arc, build, peak, autod, target, bpm; int8_t energy; uint8_t space;
    struct { uint8_t prof, lock, dens; int8_t oct, filt; uint8_t res, wob, bright, drive, slide, retrig, rate, crush, echo, level; int8_t inst; uint8_t vary, mel, rhy, pit, chg, mute, send, midi; int8_t porta, pan; uint8_t vibr, trem, gate, tremor, swing, aglide, uon, autopan, aprate, mutate; } l[NLANE];
    uint8_t palette, screen, glow, back, backdim, vlimit, pic[3], sync;   /* the look, VOICES LIMIT, RESET's three pictures, SYNC */
} save_t;
typedef char save_fits[sizeof(save_t) <= 256u ? 1 : -1];          /* settings_save takes at most 256 bytes */
#define SAVE_VER 16
/* older records, read and brought up to date: a lane of 33 bytes (11, 1.0), 34 (12, no PAN RATE), 35 (13, 14: no
 * MUTATE), 36 since; the tail 3 bytes before 14 (no BACK), 5 before 16 (no LIMIT, pictures, SYNC) */
#define SAVE_HEAD 13u
static uint32_t save_lane(uint32_t v) { return v <= 11u ? 33u : v == 12u ? 34u : v <= 14u ? 35u : 36u; }
static uint32_t save_tail(uint32_t v) { return v <= 13u ? 3u : v <= 15u ? 5u : 10u; }
static uint32_t save_size(uint32_t v) { return SAVE_HEAD + NLANE * save_lane(v) + save_tail(v); }
typedef char save_bytes[sizeof(save_t) == SAVE_HEAD + NLANE * 36u + 10u ? 1 : -1];   /* bytes only, no padding: the copy below relies on it */
static void save_up(const uint8_t *o, uint32_t v, save_t *S)
{
    uint8_t *d = (uint8_t *)S;
    uint32_t L = sizeof S->l[0], lo = save_lane(v), l;
    memset(S, 0, sizeof *S);
    memcpy(d, o, SAVE_HEAD);
    for (l = 0; l < NLANE; l++) memcpy(d + SAVE_HEAD + l * L, o + SAVE_HEAD + l * lo, lo);
    memcpy(d + SAVE_HEAD + NLANE * L, o + SAVE_HEAD + NLANE * lo, save_tail(v));
    if (v < 15u) for (l = 0; l < NLANE; l++) S->l[l].mutate = l == L_SFX ? 0 : MUTATE0;   /* MUTATE came in 15 */
    if (v < 16u) { S->vlimit = VOICE_LIMIT0; S->pic[0] = 0; S->pic[1] = 1; S->pic[2] = 2; S->sync = 0x0F; }   /* LIMIT, the pictures, SYNC in 16 */
    S->ver = SAVE_VER;
}
/* the own parts, in their store: [head 16 B][lanes 20 B][to 64][each lane's bars, 32 B each]; the CRC covers all
 * after the head, which is written last, so a cut save reads as none */
#define PARTS_MAGIC 0x53545250u                 /* "PRTS" */
typedef struct { uint32_t magic, total, crc, rsv; } phead_t;
typedef struct { uint16_t bars; uint8_t on, after; } plane_t;
static uint32_t pcrc(uint32_t c, const uint8_t *p, uint32_t n)  /* CRC-32, a piece at a time (start with 0) */
{
    uint32_t k;
    c = ~c;
    while (n--) { c ^= *p++; for (k = 0; k < 8u; k++) c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1; }
    return ~c;
}
static int parts_save(void)
{
    static phead_t H;
    static plane_t L[NLANE];
    uint32_t total = 64, off, c, l;
    int rc = 0;
    for (l = 0; l < NLANE; l++) { L[l].bars = ln[l].up.bars; L[l].on = ln[l].up.on; L[l].after = ln[l].up.after; total += (uint32_t)L[l].bars * sizeof(ubar_t); }
    if (total > LONGS_LEN) return -9;                               /* cannot happen: 5 x MAXB bars fit (checked below) */
    for (off = 0; off < total && !rc; off += 0x1000u) rc = longs_erase(off);
    if (rc) return rc;
    c = pcrc(0, (const uint8_t *)L, sizeof L);
    if ((rc = longs_write(16, L, sizeof L)) != 0) return rc;
    for (off = 64, l = 0; l < NLANE; l++) {
        uint32_t n = (uint32_t)L[l].bars * sizeof(ubar_t);
        c = pcrc(c, (const uint8_t *)ubar[l], n);
        if ((rc = longs_write(off, ubar[l], n)) != 0) return rc;
        off += n;
    }
    H.magic = PARTS_MAGIC; H.total = total; H.crc = c; H.rsv = 0;
    return longs_write(0, &H, sizeof H);
}
static void parts_load(void)
{
    static phead_t H;
    static plane_t L[NLANE];
    uint32_t total = 64, off, c, l;
    if (longs_read(0, &H, sizeof H) || H.magic != PARTS_MAGIC || H.total > LONGS_LEN || longs_read(16, L, sizeof L)) return;
    for (l = 0; l < NLANE; l++) { if (L[l].bars < 1 || L[l].bars > MAXB) return; total += (uint32_t)L[l].bars * sizeof(ubar_t); }
    if (total != H.total) return;
    c = pcrc(0, (const uint8_t *)L, sizeof L);
    for (off = 64, l = 0; l < NLANE; l++) {
        uint32_t n = (uint32_t)L[l].bars * sizeof(ubar_t);
        if (longs_read(off, ubar[l], n)) { music_init(); return; }
        c = pcrc(c, (const uint8_t *)ubar[l], n);
        off += n;
    }
    if (c != H.crc) { for (l = 0; l < NLANE; l++) { int32_t b; for (b = 0; b < MAXB; b++) ubar_clear((int32_t)l, b); } return; }
    for (l = 0; l < NLANE; l++) {
        int32_t b;
        ln[l].up.bars = L[l].bars; ln[l].up.on = L[l].on != 0; ln[l].up.after = (uint8_t)(L[l].after % NAF); ln[l].up.ver++;
        for (b = L[l].bars; b < MAXB; b++) ubar_clear((int32_t)l, b);
    }
}
typedef char parts_fit[64 + NLANE * MAXB * sizeof(ubar_t) <= LONGS_LEN ? 1 : -1];   /* the whole store always fits */
typedef char ubar_size[sizeof(ubar_t) == 48u ? 1 : -1];          /* 48 bytes a bar, as the store's size assumes */
static void state_get(save_t *P)                                /* everything into a save record */
{
    save_t S;
    int32_t l;
    memset(&S, 0, sizeof S);
    S.ver = SAVE_VER; S.palette = (uint8_t)palette; S.screen = (uint8_t)screen_lvl; S.glow = (uint8_t)glow_on; S.back = (uint8_t)back_pic; S.backdim = (uint8_t)(back_dim | back_cyc << 6); S.vlimit = (uint8_t)voice_limit; S.pic[0] = (uint8_t)pick[0]; S.pic[1] = (uint8_t)pick[1]; S.pic[2] = (uint8_t)pick[2]; S.sync = (uint8_t)((clk_out_on ? 1u : 0u) | (clk_in_on ? 2u : 0u) | (notes_in_on ? 4u : 0u) | (cc_out_on ? 8u : 0u) | (mkm_glue + 1u) << 4);   /* CYCLE in the top two bits */ S.energy = (int8_t)energy; S.space = (uint8_t)space; S.key = (uint8_t)key; S.scale = (uint8_t)scale_sel; S.prog = (uint8_t)prog_sel; S.bpc = (uint8_t)bpc; S.arc = (uint8_t)arc_on;
    S.build = (uint8_t)build_ph; S.peak = (uint8_t)peak_ph; S.autod = (uint8_t)auto_drop; S.target = (uint8_t)target; S.bpm = (uint8_t)seq_bpm;
    for (l = 0; l < (int32_t)NLANE; l++) {
        S.l[l].prof = ln[l].prof; S.l[l].lock = ln[l].lock; S.l[l].dens = ln[l].dens; S.l[l].oct = ln[l].oct; S.l[l].filt = (int8_t)fxu[l].filt;
        S.l[l].res = (uint8_t)fxu[l].res; S.l[l].wob = (uint8_t)fxu[l].wob; S.l[l].bright = (uint8_t)fxu[l].bright; S.l[l].drive = (uint8_t)fxu[l].drive;
        S.l[l].slide = (uint8_t)fxu[l].slide; S.l[l].retrig = (uint8_t)fxu[l].retrig; S.l[l].rate = (uint8_t)fxu[l].rtg_rate; S.l[l].crush = (uint8_t)fxu[l].crush;
        S.l[l].echo = (uint8_t)fxu[l].echo; S.l[l].level = (uint8_t)fxu[l].level; S.l[l].inst = (int8_t)fxu[l].inst; S.l[l].vary = (uint8_t)fxu[l].vary;
        S.l[l].mel = ln[l].mel; S.l[l].rhy = ln[l].rhy; S.l[l].pit = ln[l].pit; S.l[l].chg = ln[l].chg; S.l[l].mute = ln[l].mute; S.l[l].send = (uint8_t)fxu[l].send; S.l[l].midi = midi_chan[l];
        S.l[l].porta = (int8_t)fxu[l].porta; S.l[l].pan = (int8_t)fxu[l].pan; S.l[l].vibr = (uint8_t)fxu[l].vibr; S.l[l].trem = (uint8_t)fxu[l].trem;
        S.l[l].gate = (uint8_t)fxu[l].gate; S.l[l].tremor = (uint8_t)fxu[l].tremor; S.l[l].swing = (uint8_t)fxu[l].swing; S.l[l].aglide = (uint8_t)fxu[l].aglide; S.l[l].uon = ln[l].up.on; S.l[l].autopan = (uint8_t)fxu[l].autopan; S.l[l].aprate = (uint8_t)fxu[l].aprate;
        S.l[l].mutate = (uint8_t)fxu[l].mutate;
    }
    *P = S;
}
static void do_save(void)
{
    static save_t S;
    int32_t rc;
    state_get(&S);
    rc = settings_save(&S, sizeof S);
    if (!rc) rc = parts_save();
    toast(rc ? "SAVE FAILED" : "SAVED");
}
/* a save record into everything; setup: the look and the MIDI channels too (the power-on record, not a set) */
static void state_put(const save_t *P, int setup)
{
    const save_t S = *P;
    int32_t l;
    {
        if (setup) { palette = S.palette % 6u; screen_lvl = clampi(S.screen, 25, 100) / 25 * 25; glow_on = S.glow != 0; back_pic = S.back % (NPIC + 1); back_dim = S.backdim & 63 ? clampi(S.backdim & 63, 10, 60) : 30; back_cyc = S.backdim >> 6;
                    voice_limit = S.vlimit ? clampi(S.vlimit, 20, 100) : VOICE_LIMIT0; pick[0] = S.pic[0] % NPIC; pick[1] = S.pic[1] % NPIC; pick[2] = S.pic[2] % NPIC;
                    clk_out_on = S.sync & 1u; clk_in_on = (S.sync >> 1) & 1u; notes_in_on = (S.sync >> 2) & 1u; cc_out_on = (S.sync >> 3) & 1u;
                    mkm_glue = (uint8_t)(S.sync >> 4 & 3u ? (S.sync >> 4 & 3u) - 1u : 1u); }   /* GLUE + 1 in bits 4, 5; 0, an older save: SOFT */
        energy = clampi(S.energy, -50, 50); space = clampi(S.space, 0, 100);
        set_key(S.key % 12u); scale_sel = S.scale < NSCALE ? S.scale : 0; prog_sel = S.prog <= NPROG ? S.prog : 0; bpc = clampi(S.bpc, 1, 4);
        { int32_t was = arc_on; arc_on = S.arc != 0; build_ph = clampi(S.build, 2, 16); if (arc_on && (setup || !was)) arc_restart(seq_playing ? cur_bar() + 1 : 0); } peak_ph = clampi(S.peak, 1, 8); auto_drop = S.autod != 0; target = S.target % NPROF; set_bpm(S.bpm);
        for (l = 0; l < (int32_t)NLANE; l++) {
            ln[l].prof = (uint8_t)(S.l[l].prof % NPROF); ln[l].lock = S.l[l].lock != 0; ln[l].dens = (uint8_t)clampi(S.l[l].dens, 0, 100); ln[l].oct = (int8_t)clampi(S.l[l].oct, -1, 1);
            fxu[l].filt = clampi(S.l[l].filt, -100, 100); fxu[l].res = clampi(S.l[l].res, 0, 100); fxu[l].wob = clampi(S.l[l].wob, 0, 5); fxu[l].bright = clampi(S.l[l].bright, 0, 100);
            fxu[l].drive = clampi(S.l[l].drive, 0, 100); fxu[l].slide = clampi(S.l[l].slide, 0, 100); fxu[l].retrig = clampi(S.l[l].retrig, 0, 100); fxu[l].rtg_rate = clampi(S.l[l].rate, 1, 3);
            fxu[l].crush = clampi(S.l[l].crush, 0, 100); fxu[l].echo = clampi(S.l[l].echo, 0, 100); fxu[l].level = clampi(S.l[l].level, 0, 100);
            fxu[l].vary = clampi(S.l[l].vary, 0, 100);
            ln[l].mel = (uint8_t)(S.l[l].mel % 100u); ln[l].rhy = (uint8_t)clampi(S.l[l].rhy, 0, 100); ln[l].pit = (uint8_t)clampi(S.l[l].pit, 0, 100);
            ln[l].chg = (uint8_t)clampi(S.l[l].chg, 0, 100); ln[l].mute = S.l[l].mute != 0; fxu[l].send = clampi(S.l[l].send, 0, 100);
            fxu[l].porta = clampi(S.l[l].porta, -100, 100); fxu[l].pan = clampi(S.l[l].pan, -100, 100); fxu[l].vibr = clampi(S.l[l].vibr, 0, 100);
            fxu[l].trem = clampi(S.l[l].trem, 0, 100); fxu[l].gate = clampi(S.l[l].gate, 0, 100); fxu[l].tremor = clampi(S.l[l].tremor, 0, 3); fxu[l].swing = clampi(S.l[l].swing, 0, 100); fxu[l].aglide = clampi(S.l[l].aglide, 0, 100); fxu[l].autopan = clampi(S.l[l].autopan, 0, 100); fxu[l].aprate = clampi(S.l[l].aprate, 0, 7); fxu[l].mutate = l == L_SFX ? 0 : clampi(S.l[l].mutate, 0, 100); if (!setup) ln[l].up.on = S.l[l].uon != 0; if (setup) midi_chan[l] = (uint8_t)(S.l[l].midi > 16u ? 16u : S.l[l].midi);
            fxu[l].inst = clampi(S.l[l].inst, -1, l == L_SFX ? (int32_t)NSX - 1 : l == L_DRUMS ? (int32_t)NKIT - 1 : (int32_t)NPATCH - 1);
        }
    }
}
static int do_load(void)                                        /* 1: a saved set came back */
{
    static save_t S;
    static uint8_t old[sizeof(save_t)];
    int got = 0;
    if (settings_load(&S, sizeof S) == 0 && S.ver == SAVE_VER) got = 1;
    else {
        uint32_t v;
        for (v = SAVE_VER - 1u; v >= 11u && !got; v--) if (settings_load(old, save_size(v)) == 0 && old[0] == v) { save_up(old, v, &S); got = 1; }
    }
    if (got) state_put(&S, 1);
    parts_load();
    return got;
}

/* SETS (SONG): eight sets of everything but your parts (styles, knobs, mutes, key, tempo, effects, which lanes play
 * your part), kept in their own flash sector and in RAM, so LOAD is at once, also while playing; STORE writes the
 * sector (only while stopped: an erase stops the sound) */
#define NSETS 8
#define SETS_MAGIC 0x53544553u                  /* "SETS" */
static save_t sets[NSETS];
static uint32_t sets_used, sets_dirty;
static int32_t set_idx, set_clear_turns;
typedef char sets_fit[16 + NSETS * sizeof(save_t) <= 0x1000u ? 1 : -1];   /* all of them in the one sector */
static void sets_load(void)
{
    static uint8_t old[sizeof(save_t)];
    uint32_t h[4], c = 0, i, k;
    sets_used = 0;
    if (slots_read(0, h, sizeof h) || h[0] != SETS_MAGIC) return;
    if (h[1] == sizeof(save_t)) {
        if (slots_read(16, sets, sizeof sets)) return;
        for (i = 0; i < sizeof sets; i++) c = c * 31u + ((const uint8_t *)sets)[i];
    } else if (h[1] == save_size(11) || h[1] == save_size(12) || h[1] == save_size(13) || h[1] == save_size(14) || h[1] == save_size(15)) {   /* older sets: each brought up to date */
        uint32_t v = h[1] == save_size(11) ? 11u : h[1] == save_size(12) ? 12u : h[1] == save_size(13) ? 13u : h[1] == save_size(14) ? 14u : 15u;
        for (k = 0; k < NSETS; k++) {
            if (slots_read(16 + k * h[1], old, h[1])) return;
            for (i = 0; i < h[1]; i++) c = c * 31u + old[i];
            save_up(old, v, &sets[k]);
        }
    } else return;
    sets_used = c == h[3] ? h[2] : 0;
}
static int sets_save(void)
{
    uint32_t h[4] = {SETS_MAGIC, sizeof(save_t), sets_used, 0}, i;
    int rc;
    for (i = 0; i < sizeof sets; i++) h[3] = h[3] * 31u + ((const uint8_t *)sets)[i];
    if ((rc = slots_erase()) != 0 || (rc = slots_write(16, sets, sizeof sets)) != 0) return rc;
    sets_dirty = 0;
    return slots_write(0, h, sizeof h);                             /* the header last */
}
static void t_set(int32_t d) { set_idx = fmodp(set_idx + (d > 0 ? 1 : -1), NSETS); set_clear_turns = 0; }
static void v_set(char *o) { s_int(o, set_idx + 1); }
static void s_set(char *o) { s_cat(o, sets_used >> set_idx & 1u ? PSHORT[sets[set_idx].l[L_BASS].prof % NPROF] : "EMPTY"); }
static void t_setload(int32_t d)
{
    char t[24], *o;
    if (d <= 0) return;
    if (!(sets_used >> set_idx & 1u) || sets[set_idx].ver != SAVE_VER) { toast("THAT SET IS EMPTY"); return; }
    state_put(&sets[set_idx], 0);
    if (!seq_playing) form_arm(); else invalidate();
    o = s_cat(t, "SET "); o = s_int(o, set_idx + 1); s_cat(o, " LOADED"); toast(t);
    area_dirty = 1;
}
static void v_setload(char *o) { s_cat(o, "TURN"); }
static void t_setstore(int32_t d)
{
    char t[48], *o;
    if (d <= 0) return;
    state_get(&sets[set_idx]); sets_used |= 1u << set_idx; sets_dirty = 1;
    o = s_cat(t, "SET "); o = s_int(o, set_idx + 1); s_cat(o, seq_playing ? " KEPT: WRITES WHEN YOU STOP" : " STORED"); toast(t);
}
static void v_setstore(char *o) { s_cat(o, "TURN"); }
static void t_setclear(int32_t d)
{
    char t[24], *o;
    set_clear_turns = d > 0 ? set_clear_turns + 1 : 0;
    if (set_clear_turns < 3) return;
    set_clear_turns = 0;
    sets_used &= ~(1u << set_idx); sets_dirty = 1;
    o = s_cat(t, "SET "); o = s_int(o, set_idx + 1); s_cat(o, " EMPTIED"); toast(t);
}
static void v_setclear(char *o) { if (!set_clear_turns) s_cat(o, "TURN"); else { o = s_int(o, 3 - set_clear_turns); s_cat(o, " MORE"); } }
static void s_setclear(char *o) { s_cat(o, "3 RIGHT"); }

/* the drop, the moment DROP is let go: its one has passed, so the crash and the impact come now */
static void drop_hit(void)
{
    harm_t H; tools_t T;
    live_push(L_DRUMS, DK_CRASH, 26, 1, (uint32_t)inst_eff(L_DRUMS));
    live_push(L_DRUMS, DK_KICK, 26, 1, (uint32_t)inst_eff(L_DRUMS));
    live_push(L_SFX, SX_IMPACT, 26, 1, 0);
    harm_at(cur_bar(), &H); tools_make(&T, &H, LBASE[L_PAD] + key_off);
    audition(L_PAD, (uint32_t)clampi(ct(&T, 0), 24, 96), P_ORCH);   /* and the orchestra hit, on the chord's root */
}
static int is_black(int32_t k) { return (0x54Au >> ((53 + k) % 12)) & 1u; }
static int32_t stop_pos;                        /* where it stopped (a MIDI CONTINUE goes on from there) */
static int32_t white_index(int32_t k) { int32_t i, w = 0; for (i = 0; i < k; i++) if (!is_black(i)) w++; return is_black(k) ? -1 : w; }
static void start_stop(int from_top)
{
    if (seq_playing && !from_top) { stop_pos = cur_step(); frozen_step = 0; seq_stop_req = 1; form_arm(); return; }   /* the next PLAY starts from the top, with a new INTRO */
    if (from_top) { if (seq_playing) { seq_stop_req = 1; while (seq_playing) platform_poll(); } frozen_step = 0; launch_bar = -1; arc_restart(0); invalidate_from(0); }
    while (bars_update()) ;                                         /* the first bars exist before the clock starts */
    seq_start_step = frozen_step;
    seq_start_req = 1;
}
/* PLAY: stopped, it starts from the top with an INTRO (SEL + PLAY: everything at once); playing, it begins the END
 * (SEL + PLAY, or PLAY again during the END: stop now) */
static void play_button(int held)
{
    if (!seq_playing) {
        if (held || arc_on) form_reset();
        else if (intro_from < 0) form_intro(0);                     /* normally chosen already while stopped (form_arm) */
        start_stop(1);
        toast(held || arc_on ? "PLAY" : "INTRO");
        return;
    }
    if (held || end_from >= 0) { start_stop(0); toast("STOPPED"); return; }
    form_end(cur_bar()); toast("END: THE LANES FADE OUT");
}
/* a group button: the group; pressed again, its next setting. From EDIT: back to the group. */
static void group_btn(int32_t g)
{
    if (demo_on) { demo_on = 0; tr_on = 0; area_dirty = 1; return; }               /* out of DEMO, back where you were */
    if (setup_on) setup_on = 0;
    else if (edit_on) edit_on = 0;
    else if (grp == g) rowi[g] = fmodp(rowi[g] + 1, nrows(g));
    grp = g;
    area_dirty = 1;
}
static void clear_bar_ui(void)                                  /* EDIT held: this bar (the last one goes) */
{
    char t[24], *o;
    int32_t b = cursor >> 4, last = b == ln[sel].up.bars - 1 && b > 0;
    if (b >= ln[sel].up.bars) return;
    undo_save(sel, -1);
    pat_clear_bar(sel, b);
    o = s_cat(t, "BAR "); o = s_int(o, b + 1); s_cat(o, last ? " REMOVED" : " CLEARED"); toast(t);
    cursor = clampi(cursor, 0, nav_steps(sel) - 1);
}
static void edit_key(int32_t k, int32_t sel_held_now)
{
    int32_t n = nav_steps(sel), wi = white_index(k), l = sel;
    undo_save(l, 5 << 20 | cursor);
    if (HITS(sel)) {
        int32_t nk = sel == L_DRUMS ? NDK : NSX;
        if (wi >= 0 && wi < nk) {
            UKIND(l, cursor) ^= (uint16_t)(1u << wi); pat_touched(l, cursor >> 4);
            if (!seq_playing) audition((uint32_t)sel, (uint32_t)wi, sel == L_SFX ? 0u : fxu[L_DRUMS].inst >= 0 ? (uint32_t)fxu[L_DRUMS].inst : style_inst(L_DRUMS, ln[L_DRUMS].prof));
        }
        else cursor = clampi(cursor + 1, 0, nav_steps(sel) - 1);
        area_dirty = 1; return;
    }
    if (wi < 0) {                                                   /* black keys: rest, SEL + black: tie */
        if ((cursor >> 4) < ln[l].up.bars) {
            if (sel_held_now) { int32_t s; for (s = cursor - 1; s >= 0; s--) if (UK(l, s) != EMPTY) { ULEN(l, s) = (uint8_t)clampi(cursor - s + 1, 1, 16); break; } }
            else UK(l, cursor) = EMPTY;
            ln[l].up.ver++; invalidate_now();
        }
        cursor = clampi(cursor + 1, 0, n - 1); area_dirty = 1; return;
    }
    {
        int32_t s;
        UK(l, cursor) = (int8_t)(wi - 4 + 7 * entry_oct); ULEN(l, cursor) = (uint8_t)entry_len;
        pat_touched(l, cursor >> 4);
        n = nav_steps(sel);
        for (s = 1; s < entry_len && cursor + s < ln[l].up.bars * 16; s++) UK(l, cursor + s) = EMPTY;
        if (!seq_playing) {                                         /* hear it */
            harm_t H; tools_t T; uint8_t nt;
            harm_at(cur_bar(), &H); tools_make(&T, &H, LBASE[sel] + ln[sel].oct * 12 + key_off);
            nt = (uint8_t)clampi(stp(&T, UK(l, cursor)), 0, 127);
            audition((uint32_t)sel, nt, (uint32_t)inst_eff(sel));
        }
        cursor = clampi(cursor + entry_len, 0, n - 1);
        area_dirty = 1;
    }
}

/* ---- the keys play the lane (the white bar beside it), F3..G5 plus OCT- / OCT+; drums and sfx: their sounds on the
 * white keys. On EDIT they enter steps. */
/* RECORD (REC on EDIT, while playing): what you play goes into your part at the bar playing, on the nearest 16th; a
 * held note gets its length when you let go. Past the part's end it grows by the bar right after it, further on it
 * goes round the part's bars. Changes land from the next bar (this one has played them already) */
static int32_t rec_at[27] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
static int32_t rec_q0[27];
static int32_t rec_q(void) { return cur_step() + (vis_frac >= 32768u ? 1 : 0); }
static void rec_press(int32_t l, int32_t key, int32_t note_or_kind)
{
    upat_t *U = &ln[l].up;
    int32_t q = rec_q(), sb = q >> 4, st = q & 15, pb, at;
    pb = sb < U->bars ? sb : sb == U->bars && sb < MAXB ? sb : sb % (U->bars ? U->bars : 1);
    at = pb * 16 + st;
    if (HITS(l)) UKIND(l, at) |= (uint16_t)(1u << note_or_kind);
    else {
        harm_t H; tools_t T;
        harm_at(sb, &H); tools_make(&T, &H, LBASE[l] + ln[l].oct * 12 + key_off);
        UK(l, at) = (int8_t)note_to_k(&T, note_or_kind); ULEN(l, at) = 1;
        rec_at[key] = at; rec_q0[key] = q;
    }
    if (pb >= U->bars) U->bars = (uint16_t)(pb + 1);
    U->on = 1; U->ver++;
    invalidate_from(cur_bar() + 1);
}
static void rec_release(int32_t l, int32_t key)
{
    int32_t at = rec_at[key], len;
    if (at < 0 || HITS(l)) return;
    len = clampi(rec_q() - rec_q0[key], 1, 16);
    ULEN(l, at) = (uint8_t)len;
    ln[l].up.ver++;
    invalidate_from(cur_bar() + 1);
    rec_at[key] = -1;
}
/* the keys play the marked lane; on PAD a key is a chord in key: the triad on that note (SEL: the sus4) */
/* EDIT opens where the music is: on your part's bar that plays now; and while the lane plays the style (your part is
 * off), your bars 1-4 show what the style plays from this bar on (the bars made so far), to change from. Only a part
 * that is empty, or that EDIT filled itself before and you have not touched, is filled; it stays off until you change
 * a step, and then all of it plays */
static void edit_enter(void)
{
    int32_t l = sel, cb = cur_bar(), b, n = 0;
    upat_t *U = &ln[l].up;
    if (U->on) { if (cb < U->bars) cursor = cb * 16; return; }
    if (pat_empty(l) || auto_bar[l]) {
        for (b = 0; b < 4 && b < MAXB; b++) if (pat_grab_at(l, b, cb + b)) n = b + 1; else break;
        if (n) { U->bars = (uint16_t)n; U->on = 0; U->ver++; invalidate_now(); }   /* shown, not played: the style goes on */
        auto_bar[l] = n;
    }
    cursor = 0;
}
static void keys_play(uint32_t pressed, uint32_t released, int sel_held_now)
{
    int32_t k, l = sel, rec = edit_on && rec_on && seq_playing;
    for (k = 0; k < 27; k++) {
        if (released >> k & 1u) { live_push((uint32_t)l, 0, (uint32_t)k, 0, 0); keys_down &= ~(1u << k); if (rec) rec_release(l, k); }
        if (!(pressed >> k & 1u)) continue;
        keys_down |= 1u << k;
        if (HITS(l)) {
            int32_t wi = white_index(k);
            if (wi < 0 || wi >= (l == L_DRUMS ? NDK : NSX)) continue;
            live_push((uint32_t)l, (uint32_t)wi, (uint32_t)k, 1, (uint32_t)inst_eff(l));
            if (rec) rec_press(l, k, wi);
        } else {
            int32_t note = clampi(53 + k + 12 * kb_oct, 0, 119);
            if (l == L_PAD) {
                int32_t c3[3];
                key_chord(cur_bar(), note, sel_held_now, c3);
                live_push3((uint32_t)l, (uint32_t)clampi(c3[0], 1, 119), (uint32_t)clampi(c3[1], 1, 119), (uint32_t)clampi(c3[2], 1, 119),
                           (uint32_t)k, 1, (uint32_t)inst_eff(l));
            } else live_push((uint32_t)l, (uint32_t)note, (uint32_t)k, 1, (uint32_t)inst_eff(l));
            if (rec) rec_press(l, k, note);
        }
    }
}
/* how many steps a knob's value has from end to end (0: a list, a switch), for the faster turns (knob_accel.h) */
static int32_t turn_steps(turn_fn t)
{
    static const turn_fn PCT[] = {t_dens, t_res, t_bright, t_drive, t_send, t_mut, t_vary, t_level, t_vibr, t_trem, t_gate, t_swing,
                                  t_apan, t_slide, t_rtg, t_crush, t_echo, t_energy, t_space, t_mel, t_rhy, t_pit, t_chg, t_aglide};
    uint32_t i;
    if (t == t_filt || t == t_porta || t == t_pan) return 200;
    for (i = 0; i < sizeof PCT / sizeof PCT[0]; i++) if (PCT[i] == t) return 100;
    return 0;
}
static void input(void)
{
    static knob_accel_t acc[7];
    uint32_t rel, b = fm1_input_edges(&rel), keys = fm1_input_note_edges(), now = fm1_in.notes;
    int32_t e, k, held = (fm1_in.buttons >> BTN_SEL) & 1u;
    static uint32_t keys_was;
    for (e = 0; e < 7; e++) {
        int32_t d = fm1_enc_take((uint32_t)e);
        if (!d) continue;
        if (held) d *= 10;
        if (e == ENC_SELECT) { set_bpm(seq_bpm + (held ? d : knob_accel(&acc[e], fm1_ms, d, 140))); area_dirty = 1; continue; }              /* SELECT: tempo */
        if (demo_on && (e == ENC_PRESETS || e == ENC_ALGORITHM)) { demo_turn(e, d); continue; }   /* DEMO: the picture, the cuts */
        if (e == ENC_ALGORITHM) { int32_t r = 0; while (LROW[r] != sel) r++; set_sel(LROW[fmodp(r + (d > 0 ? 1 : -1), NLANE)]); continue; }   /* the lane, in screen order */
        if (e == ENC_PRESETS) {                                         /* the setting in the group */
            if (setup_on) { setup_row = fmodp(setup_row + (d > 0 ? 1 : -1), NROWS_OF(ROW_SETUP)); reset_turns = 0; }
            else if (!edit_on) rowi[grp] = fmodp(rowi[grp] + (d > 0 ? 1 : -1), nrows(grp));
            else { edit_row = fmodp(edit_row + (d > 0 ? 1 : -1), 5); clear_turns = 0; }   /* EDIT: its five pages */
            area_dirty = 1; continue;
        }
        {
            int32_t lane;
            const card_t *C = knob_card(e - ENC_KNOB1, &lane);
            if (!C->name) continue;
            if (lane >= 0) set_sel(lane);                               /* the lane you touch is the lane */
            C->turn(held ? d : knob_accel(&acc[e], fm1_ms, d, turn_steps(C->turn)));   /* (SEL held: x10 as it is) */
            last_enc = e; last_enc_ms = fm1_ms;
            area_dirty = 1;
        }
    }
    {                                                               /* SEL held alone: what it does with the buttons */
        static uint32_t sel_ms;
        static int sel_wait;
        if (b & (1u << BTN_SEL)) { sel_ms = fm1_ms; sel_wait = 1; }
        if (!held || (b & ~(1u << BTN_SEL)) || keys) sel_wait = 0;
        if (sel_wait && !setup_on && !demo_on && fm1_ms - sel_ms >= 600u) {
            sel_wait = 0;
            toast(edit_on ? "SEL+ EDIT CLEAR REC GRAB LFO NEW" : "SEL+ ENV LOCK  SEQ KEEP TEMPO");
        }
    }
    if (b & (1u << BTN_PLAY)) play_button(held);
    {                                                               /* HOME: tap = the PLAY group; hold = SETUP */
        static uint32_t home_ms;
        static int home_held, home_used;
        if (b & (1u << BTN_HOME) && held) { demo_toggle(); home_held = 0; }     /* SEL + HOME: DEMO on or off */
        else if (b & (1u << BTN_HOME)) { home_ms = fm1_ms; home_held = 1; home_used = 0; }
        if (home_held && !home_used && fm1_ms - home_ms >= 600u) { home_used = 1; demo_on = 0; tr_on = 0; setup_on = 1; edit_on = 0; reset_turns = 0; area_dirty = 1; }
        if (rel & (1u << BTN_HOME)) { if (home_held && !home_used) group_btn(G_PLAY); home_held = 0; }
    }
    if (b & (1u << BTN_FX)) group_btn(G_SOUND);
    if (b & (1u << BTN_ARP)) group_btn(G_TRK);
    if (b & (1u << BTN_GLO)) group_btn(G_SONG);
    if (b & (1u << BTN_EDIT) && demo_on) { demo_on = 0; tr_on = 0; area_dirty = 1; }
    else if (b & (1u << BTN_EDIT) && setup_on) { setup_on = 0; area_dirty = 1; }
    else if (b & (1u << BTN_EDIT)) {
        if (held && edit_on) clear_bar_ui();
        else {
            static uint8_t told;                                    /* the first times in EDIT: what its buttons do there */
            edit_on = !edit_on;
            if (edit_on) edit_enter();
            if (edit_on && told < 3) { told++; toast("EDIT: LFO FILLS  REC RECORDS"); }
            cursor = clampi(cursor, 0, nav_steps(sel) - 1); area_dirty = 1; }
    }
    if (b & (1u << BTN_SEQ)) {
        if (edit_on) {                                              /* EDIT: copy the COPY lane's pattern into this one */
            char t[40], *o;
            if (copy_src == sel) toast("COPY: PICK ANOTHER LANE (EDIT 2)");
            else if (pat_empty(copy_src)) { o = s_cat(t, LNAME[copy_src]); s_cat(o, " HAS NO PART: FILL IT FIRST"); toast(t); }
            else { undo_save(sel, -1); pat_copy(copy_src, sel); o = s_cat(t, LNAME[copy_src]); o = s_cat(o, " COPIED TO "); s_cat(o, LNAME[sel]); toast(t); }
        } else {                                                    /* LAUNCH: the queued style, at once */
            char t[40], *o;
            launch_tempo = !held;
            commit_launch();
            o = s_cat(t, PSHORT[target]); s_cat(o, held ? ", YOUR TEMPO" : ""); toast(t);
        }
        invalidate();
    }
    if (b & (1u << BTN_REC)) {
        if (edit_on) {
            if (held) { char t[24], *o; undo_save(sel, -1); pat_grab(sel, cursor >> 4); o = s_cat(t, "GRABBED INTO BAR "); s_int(o, (cursor >> 4) + 1); toast(t); }
            else { rec_on = !rec_on; if (rec_on) undo_save(sel, -1); toast(rec_on ? (seq_playing ? "RECORDING" : "RECORDING: PRESS PLAY") : "RECORDED"); area_dirty = 1; }
        }
        else if (!seq_playing) toast("DROP: PRESS PLAY FIRST");
        else { drop_press(sel); if (demo_on) demo_cut(-1, TR_FLASH); { char t[40], *o = s_cat(t, LNAME[sel]); s_cat(o, " ALONE"); toast(t); } }
    }
    if (rel & (1u << BTN_REC) && drop_seg >= 0) { drop_release(); toast(drop_tapped ? "INTER" : "DROP"); }
    if (b & (1u << BTN_ENV)) {
        if (edit_on) edit_key(1, 1);                                /* tie (key 1 = F#3, a black key) */
        else if (held) { if (sel != L_SFX) { ln[sel].lock = (uint8_t)!ln[sel].lock; toast(ln[sel].lock ? "LOCKED: KEEPS ITS PROFILE" : "UNLOCKED"); invalidate(); } }
        else { char t[32], *o = s_cat(t, LNAME[sel]); ln[sel].mute = (uint8_t)!ln[sel].mute; s_cat(o, ln[sel].mute ? " FADES OUT" : " FADES IN"); toast(t); }
        area_dirty = 1;
    }
    if (b & (1u << BTN_LFO)) {
        if (!edit_on) {                                             /* a new idea, at once */
            char t[32], *o;
            ln[sel].mel = (uint8_t)fmodp(ln[sel].mel + 1 + (int32_t)(fm1_ms % 13u), 100); invalidate();
            o = s_cat(t, LNAME[sel]); o = s_cat(o, ": MELODY "); s_int(o, ln[sel].mel); toast(t);
        } else {
            int32_t n;
            undo_save(sel, -1);
            n = pat_generate(sel, held, cursor >> 4);
            char t[40], *o;
            if (n) {
                o = s_cat(t, LNAME[sel]);
                if (fill_style >= 0) { o = s_cat(o, ": "); o = s_cat(o, PSHORT[fill_style]); o = s_cat(o, " #"); }
                else o = s_cat(o, held ? ": NEW PATTERN #" : ": VARIATION #");
                s_int(o, n - 1); toast(t); gen_count[sel] = n;
            }
            else toast("NO NEW ONE: SEL+LFO = FRESH");
        }
        area_dirty = 1;
    }
    {                                                               /* OCT- / OCT+: the keys' octave (EDIT: the entry octave); both: 0 */
        uint32_t both = (1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP);
        if ((fm1_in.buttons & both) == both && b & both) { kb_oct = 0; entry_oct = 0; }
        else if (b & (1u << BTN_OCT_DOWN)) { if (edit_on) entry_oct = clampi(entry_oct - 1, -1, 1); else kb_oct = clampi(kb_oct - 1, -2, 2); }
        else if (b & (1u << BTN_OCT_UP)) { if (edit_on) entry_oct = clampi(entry_oct + 1, -1, 1); else kb_oct = clampi(kb_oct + 1, -2, 2); }
        if (b & both) area_dirty = 1;
    }
    if (b & (1u << BTN_SAVE)) {
        if (held) { debug_on = !debug_on; isr_us_max = 0; }
        else if (seq_playing) { save_pending = 1; toast("SAVES WHEN YOU STOP"); }
        else do_save();
    }
    if (edit_on && !(rec_on && seq_playing)) {
        for (k = 0; k < 27; k++) if (keys >> k & 1u) { edit_key(k, held); area_dirty = 1; }
    } else { keys_play(keys, keys_was & ~now, held); if (edit_on) area_dirty = 1; }
    keys_was = now;
}

/* ---- the lights: every button and key glows; lit: where you are and what is on */
/* the keys that show what a lane plays: its notes as they sound (an octave folded in when out of the keys' range, the
 * keys' octave counted), the drums' and sfx's white keys as they hit */
static uint32_t lane_keys(int32_t l)
{
    uint32_t m = 0, i;
    int32_t k;
    if (l == L_DRUMS) { for (k = 0; k < 27; k++) { int32_t w = white_index(k); if (w >= 0 && w < NDK && fm1_ms - hit_ms[w] < 120u) m |= 1u << k; } return m; }
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &vc[i];
        if (v->kind == V_OFF || v->lane != (uint8_t)l) continue;
        if (l == L_SFX) { int32_t w = (int32_t)v->kind - V_WASH; for (k = 0; k < 27; k++) if (white_index(k) == w) m |= 1u << k; continue; }
        if (!v->key || v->stage == 2u || v->gate < 1764u) continue;   /* sounding, not fading out; dark its last 40 ms, so a fast
                                                                     * run of notes (the arp) blinks note by note */
        k = (int32_t)(v->arp_n > 1u && v->arpk[v->arp_i % 3u] ? v->arpk[v->arp_i % 3u] : v->key) - 53 - 12 * kb_oct;   /* an arpeggio: the note it is on */
        while (k < 0) k += 12;
        while (k > 26) k -= 12;
        m |= 1u << k;
    }
    return m;
}
static void leds(void)
{
    static uint32_t last = 0xFFFFFFFFu, lastk = 0xFFFFFFFFu;
    uint32_t m = 0, km = 0, k;
    arc_t A = arc_at(cur_bar());
    m |= (uint32_t)seq_playing << BTN_PLAY;
    m |= (uint32_t)(A.mode == A_BREAK || drop_seg >= 0) << BTN_REC;
    m |= (uint32_t)(setup_on || (!edit_on && grp == G_PLAY)) << BTN_HOME | (uint32_t)(!edit_on && grp == G_SOUND) << BTN_FX | (uint32_t)(!edit_on && grp == G_TRK) << BTN_ARP;
    m |= (uint32_t)edit_on << BTN_EDIT | (uint32_t)(!edit_on && grp == G_SONG) << BTN_GLO;
    m |= (uint32_t)(launch_bar >= 0) << BTN_SEQ | (uint32_t)ln[sel].mute << BTN_ENV | (uint32_t)save_pending << BTN_SAVE;
    m |= (uint32_t)(edit_on ? entry_oct < 0 : kb_oct < 0) << BTN_OCT_DOWN | (uint32_t)(edit_on ? entry_oct > 0 : kb_oct > 0) << BTN_OCT_UP;
    m |= (uint32_t)debug_on << BTN_SEL;
    if (edit_on) {
        for (k = 0; k < 27u; k++) {
            int32_t wi = white_index((int32_t)k);
            if (HITS(sel)) { if (wi >= 0 && wi < (sel == L_DRUMS ? NDK : NSX) && (UKIND(sel, cursor) >> wi & 1u)) km |= 1u << k; }
            else if (wi >= 0 && UK(sel, cursor) != EMPTY && wi - 4 + 7 * entry_oct == UK(sel, cursor)) km |= 1u << k;
        }
    } else {
        if (seq_playing) km = lane_keys(sel);                       /* playing: what the marked lane plays */
        else for (k = 0; k < 27u; k++) if (!HITS(sel) && (53u + k + 120u + 12u * (uint32_t)(kb_oct + 2)) % 12u == (uint32_t)key) km |= 1u << k;   /* stopped: the tonic */
        km |= keys_down;                                            /* and what you hold */
    }
    if (m != last) { for (k = 0; k < 14u; k++) fm1_led_key(k, m >> k & 1u); last = m; }
    if (km != lastk) { for (k = 0; k < 27u; k++) fm1_led_key(KEY_LED(k), km >> k & 1u); lastk = km; }
}

/* ---- the splash: the logo (4 bits a pixel, a 16-colour palette), the version in a corner */
static void splash(void)
{
    int32_t y, x;
    for (y = 0; y < 240; y += (int32_t)STRIP_H) {
        int32_t h = 240 - y < (int32_t)STRIP_H ? 240 - y : (int32_t)STRIP_H, r;
        cs_begin(y, h, C_BG);
        for (r = 0; r < h; r++) {
            const uint8_t *src = LOGO_PX + (y + r) * 120;
            uint16_t *dst = cvp + r * 240;
            for (x = 0; x < 120; x++) { dst[2 * x] = SW(LOGO_PAL[src[x] >> 4]); dst[2 * x + 1] = SW(LOGO_PAL[src[x] & 15]); }
        }
        textr(236, 226, "v" APP_VER, C_DIMG, 1);
        cs_end();
    }
}

/* the boot, then the main loop a pass at a time (the browser build runs the passes as its audio asks for time) */
static uint32_t t_frame;
/* everything as it comes: the lanes, the effects, the song, the look, the MIDI channels (patterns cleared) */
static void defaults(void)
{
    static const uint8_t CH0[NLANE] = {0, 1, 2, 9, 16, 3};
    uint32_t l;
    synth_init();
    music_init();
    for (l = 0; l < NLANE; l++) { fxu[l] = fx[l]; midi_chan[l] = CH0[l]; }
    fxu[L_LEAD].vary = 40;
    set_key(2); set_bpm(125); scale_sel = 0; prog_sel = 0; bpc = 1; energy = 0; space = 35;
    arc_on = 0; build_ph = 6; peak_ph = 4; auto_drop = 1; target = PROF_START; blend = 0;
    palette = 0; screen_lvl = 100; glow_on = 1; back_pic = 1; back_dim = 30; back_cyc = 2; fm1_glow_all();   /* BACK on: CRYSTAL, the next every 8 bars */
    voice_limit = VOICE_LIMIT0; pick[0] = 0; pick[1] = 1; pick[2] = 2; clk_out_on = clk_in_on = notes_in_on = cc_out_on = 1; mkm_glue = 1;
    if (seq_playing) invalidate_from(cur_bar()); else form_arm();
    area_dirty = 1;
}
static void app_boot(void)
{
    uint32_t t_splash;
    defaults();
    {                                                               /* without a saved set a new song at every power-on: MELODY at random */
        rng_t r;
        uint32_t l;
        int saved = do_load();
        sets_load();
        r.a = sys_seed() | 1u;
        if (!saved) for (l = 0; l < NLANE; l++) ln[l].mel = (uint8_t)((rnd(&r) >> 16) * 100u >> 16);
        form_rng.a ^= r.a;                                          /* the INTRO's order changes either way */
    }
    form_arm();                                                     /* the first INTRO, shown before PLAY */
    splash();
    t_splash = fm1_ms;
    while (fm1_ms - t_splash < 1500u) platform_poll();
    lcd_fill(0, 0, 240, 240, C_BG);
    if (glow_on) fm1_glow_all(); else fm1_glow_none();
}
/* ---- MIDI in: the clock (it sets the tempo and keeps the beat in step), START / CONTINUE / STOP, the song position,
 * notes on the marked lane (as the keys play it: chords on the pad, the drums by their GM notes, recording and step
 * entry on EDIT). MIDI out: each lane's settings as controllers on its channel */
static int32_t spp_pos = -1, ext_run, ext_ticks, ext_base;       /* ext_base: the 16th the clock's count starts at */
static uint32_t clk_seen, clk_last_ms, clk_len_q8;
static uint8_t mid_slot[128];                   /* the key slot each MIDI note plays on, + 1 (0: none) */
static uint32_t slots_busy;
static void play_from(int32_t pos)              /* CONTINUE: every lane at once, from this 16th */
{
    if (seq_playing) return;
    form_reset(); launch_bar = -1;
    frozen_step = pos; invalidate_from(0);
    while (bars_update()) ;
    seq_start_step = pos; seq_start_req = 1;
}
static void clock_in(void)
{
    uint32_t w = clk_in_w, n = w - clk_seen;
    if (!clk_in_on) { clk_seen = w; if (clk_ext) { clk_ext = 0; set_bpm(seq_bpm); } return; }
    if (n) {
        clk_seen = w; clk_last_ms = fm1_ms;
        if (ext_run) ext_ticks += (int32_t)n;
        if (w >= 25u) {
            uint32_t dt = clk_in_t[(w - 1u) % 32u] - clk_in_t[(w - 25u) % 32u], us = dt / (4u * FM1_TICKS_PER_US);   /* a beat (24 ticks) / 4: a 16th, in us */
            if (us >= 50000u && us <= 375000u) {                    /* 300 .. 40 BPM */
                uint32_t len = us * 2890u >> 8;                     /* samples a 16th, Q8 (44.1 per ms) */
                clk_len_q8 = clk_ext && clk_len_q8 ? (clk_len_q8 * 3u + len) / 4u : len;
                seq_step_len_q8 = clk_len_q8;
                seq_bpm = (int32_t)((15000000u + us / 2u) / us);
                clk_ext = 1;
            }
            if (ext_run && seq_playing && clk_ext && ext_ticks > 0) {   /* the beat: where the clock is against where we are */
                uint32_t t = clk_in_t[(w - 1u) % 32u], at = pos_ticks, len = clk_len_q8 >> 8 ? clk_len_q8 >> 8 : 1u;
                int32_t el = (int32_t)(at - t) / (int32_t)FM1_TICKS_PER_US;   /* us from the tick to our last block */
                int32_t want = ext_base * 256 + (ext_ticks - 1) * 256 / 6 + el * 256 / (int32_t)(us ? us : 1u);
                int32_t e = want - pos_q8;
                if (us < 50000u || us > 375000u) e = 0;
                if (e > 512 || e < -512) { seq_start_step = want >> 8; seq_start_req = 1; }   /* far off: jump there */
                else if (e > 12 || e < -12) seq_nudge_q8 = e * (int32_t)len / 8;            /* near: an eighth of it */
            }
        }
    }
    if (clk_ext && fm1_ms - clk_last_ms > 600u) { clk_ext = 0; set_bpm(seq_bpm); }   /* the clock stopped: our own tempo */
}
static int32_t key_for_white(int32_t wi) { int32_t k; for (k = 0; k < 27; k++) if (white_index(k) == wi) return k; return -1; }
static int32_t gm_kind(int32_t n)               /* a GM drum note: our hit */
{
    static const int8_t GM[][2] = {{35, DK_KICK}, {36, DK_KICK}, {37, DK_RIM}, {38, DK_SNARE}, {40, DK_SNARE}, {39, DK_CLAP},
                                   {42, DK_HAT}, {44, DK_HAT}, {46, DK_OHAT}, {41, DK_TOM}, {43, DK_TOM}, {45, DK_TOM}, {48, DK_TOM},
                                   {50, DK_TOM}, {47, DK_KETTLE}, {49, DK_CRASH}, {51, DK_CRASH}, {57, DK_CRASH}};
    uint32_t i;
    for (i = 0; i < sizeof GM / sizeof GM[0]; i++) if (GM[i][0] == n) return GM[i][1];
    return n >= 53 && n < 80 ? white_index(n - 53) : -1;           /* else the white keys F3 .. */
}
static void note_in(int32_t note, int32_t vel)  /* vel 0: off */
{
    int32_t l = sel, k = -1, o = kb_oct, keep, step_entry = edit_on && !(rec_on && seq_playing);
    if (note < 0 || note > 127) return;
    if (!vel) {
        k = mid_slot[note] - 1; mid_slot[note] = 0;
        if (k < 0) return;
        slots_busy &= ~(1u << k);
        if (!step_entry) keys_play(0, 1u << k, 0);
        return;
    }
    if (mid_slot[note]) note_in(note, 0);                           /* the same note again: off first */
    if (HITS(l)) {
        int32_t wi = l == L_DRUMS ? gm_kind(note) : note >= 53 && note < 80 ? white_index(note - 53) : -1;
        if (wi < 0 || (k = key_for_white(wi)) < 0) return;
    } else {
        int32_t pc = fmodp(note - 53, 12), c;
        for (c = pc; c < 27; c += 12) if (!(slots_busy >> c & 1u) && !(keys_down >> c & 1u)) { k = c; break; }
        if (k < 0) k = pc;
        o = (note - 53 - k) / 12;                                   /* exact: the keys' octave that plays this note on slot k */
    }
    slots_busy |= 1u << k; mid_slot[note] = (uint8_t)(k + 1);
    keep = kb_oct; kb_oct = o; live_lvl = (uint32_t)vel * 2u; live_ext = 1;
    if (step_entry) { edit_key(k, 0); area_dirty = 1; }
    else keys_play(1u << k, 0, 0);
    kb_oct = keep; live_lvl = 230u; live_ext = 0;
}
static void midi_in(void)
{
    uint8_t st, d1, d2;
    clock_in();
    while (midi_get(&st, &d1, &d2)) {
        if (st == 0xFA) { if (!seq_playing) { form_reset(); start_stop(1); } ext_run = 1; ext_ticks = 0; ext_base = 0; spp_pos = -1; }   /* START: the top, everything at once */
        else if (st == 0xFB) {                                          /* CONTINUE: where it stopped, or the song position */
            int32_t pos = spp_pos >= 0 ? spp_pos : stop_pos;
            if (!seq_playing) play_from(pos);
            ext_run = 1; ext_ticks = 0; ext_base = pos; spp_pos = -1;
        }
        else if (st == 0xFC) { if (seq_playing) start_stop(0); ext_run = 0; }
        else if (st == 0xF2) spp_pos = d1 | d2 << 7;
        else if (st == 0xF8) ;                                          /* the clock: clock_in() has its times */
        else if (notes_in_on && (st & 0xF0) == 0x90) note_in(d1, d2);
        else if (notes_in_on && (st & 0xF0) == 0x80) note_in(d1, 0);
    }
    if (clk_in_w != clk_seen) clock_in();
}
static void midi_cc_out(void)                   /* each lane's settings, on its channel, when they change */
{
    static const uint8_t CC[8] = {7, 10, 1, 65, 5, 74, 71, 91};    /* volume, pan, vibrato, portamento on and time, cutoff, resonance, reverb */
    static uint8_t last[NLANE][8], ch_was[NLANE];
    static uint32_t was_room;
    uint32_t l, i, room = midi_out_room();
    int fresh = room && !was_room;
    was_room = room;
    if (!room || !cc_out_on) return;
    for (l = 0; l < NLANE; l++) {
        uint32_t ch = midi_chan[l];
        const lanefx_t *F = &fx[l];
        int32_t v[8], pn = F->pan;
        if (ch > 15u || l == L_SFX) continue;
        if (fresh || ch != ch_was[l]) {                             /* a host or a channel anew: all again, and the bend's range */
            memset(last[l], 0xFF, sizeof last[l]); ch_was[l] = (uint8_t)ch;
            if (l != L_DRUMS) { mm_push(0xB0u | ch, 101, 0); mm_push(0xB0u | ch, 100, 0); mm_push(0xB0u | ch, 6, 12); mm_push(0xB0u | ch, 38, 0); mm_push(0xB0u | ch, 101, 127); mm_push(0xB0u | ch, 100, 127); }
        }
        if (F->autopan > 0 && F->aprate) {                          /* a sweep: where it is now (note by note: the ISR) */
            uint32_t per = AP_STEPS[F->aprate & 7], ph = ((vis_step % per) * 65536u + (vis_frac & 0xFFFFu)) / per;
            pn += F->autopan * SIN[(ph >> 6) & 1023u] >> 15;
        }
        pn = clampi(pn, -100, 100);
        v[0] = F->level * 127 / 100; v[1] = 64 + pn * 63 / 100; v[2] = F->vibr * 127 / 100; v[3] = F->slide > 0 ? 127 : 0;
        v[4] = F->slide * 127 / 100; v[5] = F->filt < 0 ? 127 + F->filt * 127 / 100 : 127; v[6] = F->res * 127 / 100; v[7] = F->send * 127 / 100;
        for (i = 0; i < 8u; i++) {
            if (i == 1 && F->autopan > 0 && !F->aprate) continue;
            if (l == L_DRUMS && i >= 2 && i <= 6) continue;
            v[i] = clampi(v[i], 0, 127);
            if (v[i] != last[l][i]) { mm_push(0xB0u | ch, CC[i], (uint32_t)v[i]); last[l][i] = (uint8_t)v[i]; }
        }
    }
}
static void app_pass(void)
{
    static int32_t oct_bar = -1;
    platform_poll();
    input();
    if (seq_playing && !edit_on && cur_bar() != oct_bar) { oct_bar = cur_bar(); follow_oct(sel, 0); }   /* the keys go where the lane plays */
    midi_in();
    midi_cc_out();
    if (setup_on) { static uint32_t shed_seen; int32_t c = cpu_now(); if (c != cpu_shown || shed_count != shed_seen) { cpu_shown = c; shed_seen = shed_count; area_dirty = 1; } }   /* SETUP's CPU: a reading every half second */
    if (launch_bar >= 0 && cur_bar() >= launch_bar) { commit_launch(); toast("LAUNCHED"); }
    if (seq_playing && end_from >= 0 && cur_bar() >= end_from + END_LEN) { start_stop(0); toast("THE END"); }
    fx_apply();
    bars_update();
    bars_update();
    if (save_pending && !seq_playing) { save_pending = 0; do_save(); }
    if (sets_dirty && !seq_playing) { if (sets_save()) toast("SETS NOT WRITTEN"); }   /* STORE and CLEAR land when stopped */
    leds();
    if (fm1_ms - t_frame >= 33u || area_dirty) { t_frame = fm1_ms; draw_frame(area_dirty); }
}
static void app_main(void)
{
    app_boot();
    for (;;) app_pass();
}
