/* SPDX-License-Identifier: GPL-3.0-only */
#include "save.h"
static uint32_t crc_(const uint8_t *b, uint32_t n) { uint32_t c = ~0u, i; while (n--) { c ^= *b++; for (i = 0; i < 8; i++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0); } return ~c; }
static uint32_t word_(const uint8_t *b) { return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }
static void put_(uint8_t *b, uint32_t v) { b[0] = (uint8_t)v; b[1] = (uint8_t)(v >> 8); b[2] = (uint8_t)(v >> 16); b[3] = (uint8_t)(v >> 24); }
#define OWNER 0x31505550u                                       /* "PUP1" */
int sv_what(const uint8_t *b)
{
    uint32_t i; for (i = 0; i < SV_SIZE && b[i] == 0xFF; i++) {}
    if (i == SV_SIZE) return SV_BLANK;
    return word_(b) == OWNER && word_(b + 4) == SV_SIZE && word_(b + SV_SIZE - 4) == crc_(b, SV_SIZE - 4) ? SV_OURS : SV_OTHER;
}
void sv_pack(uint8_t *b)
{
    const uint8_t *s = (const uint8_t *)P; uint32_t i;
    put_(b, OWNER); put_(b + 4, SV_SIZE); for (i = 0; i < sizeof P; i++) b[8 + i] = s[i];
    b[824] = S.bpm; b[825] = S.pushy; b[826] = S.limit; b[827] = S.silly; put_(b + SV_SIZE - 4, crc_(b, SV_SIZE - 4));
}
_Static_assert(8 + sizeof(pop_t) * NPOP == 824, "format 1");
static int in_(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
int sv_load(const uint8_t *b)
{
    uint8_t *d = (uint8_t *)P; uint32_t i; int k;
    if (sv_what(b) != SV_OURS) return 0;
    for (i = 0; i < sizeof P; i++) d[i] = b[8 + i];
    for (i = 0; i < NPOP; i++) {                                /* (whole, but still within bounds) */
        pop_t *p = &P[i]; for (k = 0; k < 3; k++) p->w[k][LETTERS] = 0;
        for (k = 0; k < STEPS; k++) if (p->p[k] >= NNOTE) p->p[k] = REST;
        p->v &= 15; p->o = (int8_t)in_(p->o, -2, 2); p->l = (uint8_t)in_(p->l, 0, 10); p->n = (uint8_t)in_(p->n, 0, 10); p->b = (int8_t)in_(p->b, -12, 12);
    }
    S.bpm = (uint8_t)in_(b[824], 80, 180); S.pushy = (uint8_t)in_(b[825], 0, 10); S.limit = (uint8_t)in_(b[826], 4, 16); S.silly = (uint8_t)in_(b[827], 0, 10);
    return 1;
}
