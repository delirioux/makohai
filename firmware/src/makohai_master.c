/* SPDX-License-Identifier: GPL-3.0-only */
/* MAKOHAI's mix bus (makohai_synth.c, after the room): the whole mix, before MASTER, so the
 * sound does not change with the knob; the limiter and the soft knee come after it.
 *   ROOM   the first reflections of a small room, stereo (six a side, 7 to 38 ms), from the dry mix over its bass: the
 *          band in one place, ahead of the reverb. Low, so the drums stay crisp; its level follows
 *          MAIN's SPACE (0: none)
 *   EQ     fixed: about 2 dB out round 300 Hz, about 2.5 dB more air on top
 *   GLUE   a compressor (SETUP's MASTER page: OFF, SOFT, FULL), left and right together, a soft knee into 2:1, some 20 ms of
 *          attack (a stroke passes), 190 ms of release; it listens over the bass, so the
 *          bass does not pump the rest; its make-up gain fixed
 * Integers only (the audio ISR) */
#define MKM_LEN 2048u
static int16_t mkm_line[MKM_LEN];
static volatile uint8_t mkm_glue = 1, mkm_room;             /* GLUE 0..2, ROOM 0..100*/
static struct {
    uint32_t w;
    int32_t hp, rl, rr, rg;                             /* the room: its low cut, its top's damping, its level now */
    int32_t a[2], b[2], t[2];                           /* the EQ's one-poles a side (Q4) */
    int32_t kl, env, g;                                 /* the compressor: its low cut, the level it hears, its gain Q12 */
} mkm = {.g = 4096};
static const uint16_t MKM_TL[6] = {331, 547, 811, 1063, 1381, 1663}, MKM_TR[6] = {397, 613, 743, 1151, 1297, 1613};
static const int16_t MKM_TG[6] = {13000, -11000, 9500, 8000, -6500, 5000};      /* Q15 */

static uint32_t mkm_isqrt(uint32_t x)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > x)
        b >>= 2;
    for (; b; b >>= 2) {
        if (x >= r + b) {
            x -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
    }
    return r;
}

/* the gain (Q12) at level e: sqrt(T / (T + e)), the make-up on top */
static int32_t mkm_gain(uint32_t e)
{
    static const uint16_t T[3] = {0, 6000, 2600}, UP[3] = {4096, 5650, 7200};
    uint32_t k = mkm_glue > 2u ? 2u : mkm_glue, t = T[k];
    if (!k)
        return 4096;
    if (e > 65535u)
        e = 65535u;
    return (int32_t)((mkm_isqrt(((t << 15) / (t + e)) << 15) * UP[k]) >> 15);
}

static int32_t mkm_q16(int32_t a, uint32_t k) { return (int32_t)(((int64_t)a * (int64_t)k) >> 16); }

/* out: the mix, left and right by turns, the lanes and the room in it; n at most a block's 256, worked 32 at a time */
static void mkm_part(int32_t *out, uint32_t n)
{
    uint32_t i, k, sum = 0, rm = mkm_room;
    int32_t g = mkm.g, dg, rt = (int32_t)(rm < 30u ? rm * 394u : 11820u + (rm - 30u) * 112u);   /* Q15 */
    mkm.rg += (rt - mkm.rg) / 16;
    if (rt - mkm.rg < 16 && mkm.rg - rt < 16)
        mkm.rg = rt;
    for (i = 0; i < n; i++) {
        int32_t x = (out[2u * i] + out[2u * i + 1u]) >> 1, y[2], el = 0, er = 0, c;
        mkm.hp += ((x << 4) - mkm.hp) >> 5;             /* (~220 Hz) */
        mkm_line[mkm.w & (MKM_LEN - 1u)] = (int16_t)rv_sat((x - (mkm.hp >> 4)) >> 1);
        for (k = 0; k < 6u; k++) {
            el += mkm_line[(mkm.w - MKM_TL[k]) & (MKM_LEN - 1u)] * MKM_TG[k] >> 14;
            er += mkm_line[(mkm.w - MKM_TR[k]) & (MKM_LEN - 1u)] * MKM_TG[k] >> 14;
        }
        mkm.w++;
        mkm.rl += ((el << 4) - mkm.rl) >> 1;            /* (~5 kHz: walls, not mirrors) */
        mkm.rr += ((er << 4) - mkm.rr) >> 1;
        y[0] = out[2u * i] + mkm_q16(mkm.rl >> 4, (uint32_t)mkm.rg << 1);
        y[1] = out[2u * i + 1u] + mkm_q16(mkm.rr >> 4, (uint32_t)mkm.rg << 1);
        for (k = 0; k < 2u; k++) {
            int32_t v = y[k] << 4;
            mkm.a[k] += mkm_q16(v - mkm.a[k], 5367u);   /* 600 Hz */
            mkm.b[k] += mkm_q16(v - mkm.b[k], 1385u);   /* 150 Hz: between them the low-mids */
            mkm.t[k] += mkm_q16(v - mkm.t[k], 41368u);  /* 7 kHz */
            v += mkm_q16(v - mkm.t[k], 26000u) - mkm_q16(mkm.a[k] - mkm.b[k], 22900u);
            y[k] = v >> 4;
        }
        c = (y[0] + y[1]) >> 1;
        mkm.kl += ((c << 4) - mkm.kl) >> 6;             /* (~110 Hz) */
        c -= mkm.kl >> 4;
        sum += (uint32_t)(c < 0 ? -c : c);
        out[2u * i] = y[0];
        out[2u * i + 1u] = y[1];
    }
    {   /* the level, a part at a time (Q8), and the gain gliding over the part to where it asks */
        int32_t e = (int32_t)((sum / n) << 8), d = e - mkm.env;
        mkm.env += d > 0 ? d >> 5 : d >> 8;
        mkm.g = mkm_gain((uint32_t)mkm.env >> 8);
    }
    dg = ((mkm.g - g) * 256) / (int32_t)n;
    if (g == 4096 && !dg)
        return;                                         /* (GLUE OFF) */
    for (i = 0; i < n; i++) {
        int32_t q = g + ((dg * (int32_t)(i + 1u)) >> 8);
        out[2u * i] = ((out[2u * i] >> 3) * q) >> 9;
        out[2u * i + 1u] = ((out[2u * i + 1u] >> 3) * q) >> 9;
    }
}

/* the peak limiter: left and right together, down in about 0.1 ms, back over some 100 ms; under MKM_LT untouched */
#define MKM_LT 27500
static int32_t mkm_le = MKM_LT;
static void mkm_block(int32_t *out, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i += 32u)
        mkm_part(out + 2u * i, n - i < 32u ? n - i : 32u);
    for (i = 0; i < n; i++) {
        int32_t l = (out[2u * i] * 73) >> 6, r = (out[2u * i + 1u] * 73) >> 6;    /* + 1.1 dB: what the EQ took */
        int32_t al = l < 0 ? -l : l, ar = r < 0 ? -r : r, a = al > ar ? al : ar;
        if (a > mkm_le) mkm_le += (a - mkm_le) >> 2;
        else if (mkm_le > MKM_LT) mkm_le -= ((mkm_le - MKM_LT) >> 12) + 1;
        if (mkm_le > MKM_LT) {
            int32_t g = (int32_t)(((uint32_t)MKM_LT << 15) / (uint32_t)mkm_le);   /* below 1, Q15 */
            l = ((l >> 4) * g) >> 11;
            r = ((r >> 4) * g) >> 11;
        }
        out[2u * i] = l;
        out[2u * i + 1u] = r;
    }
}
