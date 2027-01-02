/* SPDX-License-Identifier: GPL-3.0-only
 * The sixteen sounds. Each is one or more short voices: a wave whose pitch slides and whose level dies away. */
#include "pop.h"
#define NV 24
enum { SINE, TRI, SQUARE, SAW, NOISE };
enum { NOFILT, LOW, BAND, HIGH };
typedef struct { float ph, f, df, a, da, up, dup, vol, k, lo, bp; int32_t wait, left; uint8_t type, filt, live; } voice_t;
static voice_t V[NV];
#include "voices.h"
static unsigned char pack_[NVOICES] POP_POOL; static short vsteps_[89] POP_POOL;      /* (the sound reads them from here, never from the flash) */
static int at_, end_, pre_, vk_, cur_; static float said_; static uint8_t saying_;    /* one thing said at a time: half-bytes at_ to end_ */
static POP_HOT int unpack_(void)                                /* the next sample, -32768 to 32767 */
{
    const int c = pack_[at_ >> 1] >> ((at_ & 1) * 4) & 15, s = vsteps_[vk_]; int g = s >> 3;
    at_++; if (c & 4) g += s; if (c & 2) g += s >> 1; if (c & 1) g += s >> 2;
    pre_ += c & 8 ? -g : g; pre_ = pre_ > 32767 ? 32767 : pre_ < -32768 ? -32768 : pre_;
    vk_ += (c & 7) < 4 ? -1 : ((c & 7) - 3) * 2; vk_ = vk_ < 0 ? 0 : vk_ > 88 ? 88 : vk_;
    return pre_;
}
static void talk(int at, int end) { at_ = at; end_ = end; pre_ = vk_ = cur_ = 0; said_ = 0; saying_ = 1; }
static float SR = 44100.f, env_, dc_, dcx_;
static uint32_t nz = 0x9E3779B9u;
static struct { float len, vol, bend; } mod;

static float exp2_(float x)                                     /* 2 to the x, -30 .. 30 */
{
    float r = 1.f, f; int i = (int)x; if (x < 0 && (float)i != x) i--;
    f = (x - (float)i) * 0.69314718f;
    f = 1.f + f * (1.f + f * (0.5f + f * (0.16666667f + f * (0.04166667f + f * 0.00833333f))));
    while (i > 0) { r *= 2.f; i--; } while (i < 0) { r *= 0.5f; i++; }
    return r * f;
}
static float log2_(float x)                                     /* x > 0 */
{
    float n = 0, y; while (x >= 1.4142f) { x *= 0.5f; n += 1.f; } while (x < 0.7071f) { x *= 2.f; n -= 1.f; }
    y = (x - 1.f) / (x + 1.f);
    return n + 2.8853901f * y * (1.f + y * y * (0.33333333f + y * y * (0.2f + y * y * 0.14285714f)));
}
static inline __attribute__((always_inline)) float sin_(float p)   /* p in turns, 0 .. 1 */
{
    float x, y, s = 1.f; if (p > 0.5f) { s = -1.f; p -= 0.5f; } if (p > 0.25f) p = 0.5f - p;
    x = p * 6.2831853f; y = x * x; return s * x * (1.f - y * (0.16666667f - y * (0.00833333f - y * 0.00019841f)));
}
static inline __attribute__((always_inline)) float hiss_(void) { nz ^= nz << 13; nz ^= nz >> 17; nz ^= nz << 5; return (float)(int32_t)nz * (1.f / 2147483648.f); }

void syn_boot(float rate) { int i; SR = rate; for (i = 0; i < NV; i++) V[i].live = 0; for (i = 0; i < NVOICES; i++) pack_[i] = VOICES[i]; for (i = 0; i < 89; i++) vsteps_[i] = VSTEPS[i]; saying_ = 0; env_ = dc_ = dcx_ = 0; mod.len = mod.vol = mod.bend = 1.f; }

static voice_t *take(void)                                      /* a free one, else the quietest */
{
    int i, b = 0; for (i = 0; i < NV; i++) { if (!V[i].live) return &V[i]; if (V[i].a < V[b].a) b = i; }
    return &V[b];
}
static void tone(float at, float f, float len, int type, float vol, float to, int filt, float cut)
{
    voice_t *v = take(); float n;
    len *= mod.len; vol *= mod.vol; if (to <= 0) to = f; to *= mod.bend;
    if (type == NOISE && len > 1.2f) len = 1.2f;
    if (vol < 0.002f || len < 0.004f) return;
    if (f > SR * 0.4f) f = SR * 0.4f; if (to > SR * 0.4f) to = SR * 0.4f; if (cut > SR * 0.155f) cut = SR * 0.155f;
    n = len * SR;
    v->type = (uint8_t)type; v->filt = (uint8_t)filt; v->ph = 0; v->f = f / SR; v->df = exp2_(log2_(to / f) / n);
    v->a = 1.f; v->da = exp2_(log2_(0.0008f / vol) / n); v->vol = vol; v->up = 0; v->dup = 1.f / (0.004f * SR);
    v->k = filt ? 2.f * sin_(cut / SR * 0.5f) : 0; v->lo = v->bp = 0;
    v->wait = (int32_t)(at * SR); v->left = (int32_t)n; v->live = 1;
}
/* the corner of a square or a saw rounded, so that high notes stay clean */
static inline __attribute__((always_inline)) float blep(float p, float d)
{
    if (p < d) { p /= d; return p + p - p * p - 1.f; }
    if (p > 1.f - d) { p = (p - 1.f) / d; return p * p + p + p + 1.f; }
    return 0;
}
void syn_note(const pop_t *p, int note, float wild)
{
    static const uint8_t SCALE[NNOTE] = {0, 3, 5, 7, 10, 12, 15, 17, 19, 22};
    float q, f; int i;
    if (!p->l || note >= NNOTE) return;
    q = exp2_((float)p->o + (float)SCALE[note] / 12.f);
    if (wild > 0 && (float)eng_random(1000) < wild * 1000.f) { static const float W[3] = {0.5f, 1.5f, 2.f}; q *= W[eng_random(3)]; }
    f = 110.f * q;
    mod.len = exp2_(((float)p->n - 5.f) / 2.5f); mod.vol = exp2_(1.5f * log2_((float)p->l / 7.f)); mod.bend = exp2_((float)p->b / 12.f);
    switch (p->v) {
    case 0: tone(0, 150 * q, 0.24f, SINE, 0.9f, 42 * q, 0, 0); break;                       /* thumping kick */
    case 1: tone(0, 100, 0.05f, NOISE, 0.24f, 0, HIGH, 6800 * q); break;                    /* ticky hi-hat */
    case 2: tone(0, 100, 0.16f, NOISE, 0.6f, 0, BAND, 1500 * q); break;                     /* clap */
    case 3: tone(0, f / 2, 0.2f, SAW, 0.42f, 0, LOW, 500); break;                           /* rolling bass */
    case 4: tone(0, f / 2, 0.14f, SQUARE, 0.3f, 0, LOW, 700); break;                        /* jumpy bass */
    case 5: tone(0, f * 4, 0.16f, TRI, 0.3f, f * 7, 0, 0); tone(0.16f * mod.len, f * 7, 0.34f, TRI, 0.3f, f * 3.4f, 0, 0); break;   /* meow */
    case 6: for (i = 2; i < 5; i++) tone(0, f * (float)i, 0.95f, TRI, 0.12f, 0, 0, 0); break;   /* dreamy chord */
    case 7: tone(0, f * 4, 0.11f, SQUARE, 0.07f, 0, 0, 0); break;                           /* fast sparkles */
    case 8: tone(0, f * 2, 0.24f, SQUARE, 0.13f, 0, LOW, 2200); break;                      /* main tune */
    case 9: tone(0, f * 4, 0.6f, SINE, 0.2f, 0, 0, 0); tone(0, f * 11, 0.25f, SINE, 0.05f, 0, 0, 0); break;   /* little bell */
    case 10: tone(0, 880 * q, 0.05f, SQUARE, 0.06f, 0, 0, 0); break;                        /* stuck beep */
    case 11: tone(0, f * 2, 0.8f, TRI, 0.26f, f * 0.7f, 0, 0); break;                       /* sad droop */
    case 12: tone(0, 2200 * q, 0.16f, SAW, 0.12f, 120 * q, 0, 0); break;                    /* laser zap */
    case 13: for (i = 0; i < 4; i++) tone((float)i * 0.026f, 175 * q, 0.024f, SAW, 0.36f, 120 * q, LOW, 1100); break;   /* frog croaks */
    case 14: tone(0, f * 4, 0.16f, TRI, 0.22f, 0, 0, 0); break;                             /* question */
    default: for (i = 0; i < 4; i++) tone((float)i * 0.09f, 55 * q, 0.09f, SAW, 0.42f, 0, LOW, i & 1 ? 950 : 250); break;   /* monster wobble */
    }
    mod.len = mod.vol = mod.bend = 1.f;
}
void syn_boom(void) { tone(0, 900, 1.6f, SAW, 0.35f, 30, LOW, 2400); tone(0, 110, 2.f, SINE, 0.9f, 28, 0, 0); tone(0, 100, 1.2f, NOISE, 0.6f, 0, LOW, 1800); }
void syn_blip(float hz, float s, float vol) { tone(0, hz, s, SQUARE, vol, 0, 0, 0); }

void syn_buzz(void)                                             /* wrong! a quiz's buzzer: two low notes that rub, three times over so that it holds */
{
    int i; for (i = 0; i < 3; i++) { const float t = 0.11f * (float)i; tone(t, 98, 0.24f, SAW, 0.42f, 0, LOW, 1500); tone(t, 104.5f, 0.24f, SQUARE, 0.26f, 0, LOW, 1100); }
}
void syn_hi(void) { talk(HI_AT, HI_END); }                      /* FM-Bot */
void syn_read(void) { talk(READ_AT, READ_END); }   /* the last screen's message, read out */
int syn_talking(void) { return saying_; }
void syn_hush(void) { saying_ = 0; }
void syn_nope(void) { talk(NOPE_AT, NOPE_END); }                 /* "nope!", said out loud; again from the start if it is already saying it */
void syn_chime(float hz) { tone(0, hz, 0.9f, TRI, 0.4f, 0, 0, 0); tone(0, hz * 2, 0.6f, SINE, 0.18f, 0, 0, 0); tone(0, hz / 2, 0.7f, TRI, 0.16f, 0, 0, 0); }

void syn_alarm(int n)                                           /* soft, and it ends: silly, not frightening */
{
    const float v = 0.34f - 0.025f * (float)n, f = (n & 1 ? 392.f : 523.25f) * (1.f - 0.03f * (float)n);
    if (n < 8) { tone(0, f, 0.55f, TRI, v, n == 7 ? f * 0.55f : 0, 0, 0); tone(0, f * 2, 0.3f, SINE, v * 0.3f, n == 7 ? f * 1.1f : 0, 0, 0); }
    else if (n == 8) { tone(0, 440, 0.16f, TRI, 0.3f, 770, 0, 0); tone(0.16f, 770, 0.45f, TRI, 0.3f, 400, 0, 0); }
}
void syn_egg(int what)
{
    if (what < 20) { const float f = 220.f * exp2_((float)what / 12.f); tone(0, f, 0.09f, TRI, 0.26f, f * 1.3f, 0, 0); }
    else if (what == 20) { tone(0, 420, 0.35f, SINE, 0.6f, 60, 0, 0); tone(0, 100, 0.14f, NOISE, 0.3f, 0, BAND, 900); tone(0.38f, 90, 0.2f, SINE, 0.5f, 190, 0, 0); }
    else syn_cake(8);
}
void syn_cake(int cakes)                                        /* each cake adds a cat on top, and they all meow at once */
{
    /* C3 G3 C4 E4 Bb4 D5 F5 Bb5 */
    static const float NOTE[8] = {130.81f, 196.00f, 261.63f, 329.63f, 466.16f, 587.33f, 698.46f, 932.33f};
    int i; for (i = 0; i < cakes && i < 8; i++) {               /* me: up to the note. ow: from it, sinking */
        const float v = i < 2 ? 0.3f : 0.24f, f = NOTE[i];
        tone(0, f * 0.6f, 0.11f, TRI, v, f, 0, 0); tone(0.1f, f, cakes == 8 ? 2.2f : 0.8f, TRI, v, f * 0.62f, 0, 0);
    }
}

POP_HOT void syn_run(float *out, uint32_t n)
{
    uint32_t i; int k;
    for (i = 0; i < n; i++) out[i] = 0;
    for (k = 0; k < NV; k++) {
        voice_t *v = &V[k];
        for (i = 0; i < n && v->live; i++) {
            float x, d = v->f;
            if (v->wait > 0) { v->wait--; continue; }
            if (v->type == SINE) x = sin_(v->ph);               /* (no switch: its table would be in the flash) */
            else if (v->type == TRI) x = v->ph < 0.5f ? 4.f * v->ph - 1.f : 3.f - 4.f * v->ph;
            else if (v->type == SQUARE) { float h = v->ph + 0.5f; if (h >= 1.f) h -= 1.f; x = (v->ph < 0.5f ? 1.f : -1.f) + blep(v->ph, d) - blep(h, d); }
            else if (v->type == SAW) x = 2.f * v->ph - 1.f - blep(v->ph, d);
            else x = hiss_();
            if (v->filt) {
                float hi; v->lo += v->k * v->bp; hi = x - v->lo - 1.1f * v->bp; v->bp += v->k * hi;
                x = v->filt == LOW ? v->lo : v->filt == BAND ? v->bp : hi;
            }
            if (v->up < 1.f) { v->up += v->dup; if (v->up > 1.f) v->up = 1.f; }
            out[i] += x * v->a * v->vol * v->up;
            v->a *= v->da; v->ph += d; v->f *= v->df; if (v->ph >= 1.f) v->ph -= 1.f;
            if (--v->left <= 0) v->live = 0;
        }
    }
    for (i = 0; i < n && saying_; i++) {                        /* the voice */
        out[i] += ((float)cur_ * (1.f - said_) + (float)pre_ * said_) * (0.6f / 25400.f);
        said_ += 11025.f / SR; while (said_ >= 1.f && saying_) { said_ -= 1.f; cur_ = pre_; if (at_ < end_) unpack_(); else saying_ = 0; }
    }
    for (i = 0; i < n; i++) {                                   /* never louder than it should be, however many are open */
        float x = out[i] * 0.9f, a, g;
        dc_ = x - dcx_ + 0.9975f * dc_; dcx_ = x; x = dc_;
        a = x < 0 ? -x : x; env_ += (a - env_) * (a > env_ ? 0.02f : 0.00015f);
        g = env_ > 0.35f ? 0.35f / env_ : 1.f; x *= g;
        x /= 1.f + 0.35f * x * x; out[i] = x > 0.95f ? 0.95f : x < -0.95f ? -0.95f : x;
    }
}
