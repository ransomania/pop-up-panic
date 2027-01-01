/* SPDX-License-Identifier: GPL-3.0-only
 * The pop-ups and the knobs as one record, for the host to keep. The FM-1's save space is shared with other firmwares, so a
 * record knows its owner: anything that isn't ours, or isn't whole, is never loaded. */
#ifndef POP_SAVE_H
#define POP_SAVE_H
#include "pop.h"
#define SV_SIZE 832u                                            /* FIXED, format 1: "PUP1", length, 0; 16 pop-ups of 51; 4 knobs; CRC-32 */
enum { SV_BLANK, SV_OURS, SV_OTHER };
int sv_what(const uint8_t *b);                                  /* whose SV_SIZE bytes are these? */
void sv_pack(uint8_t *b);
int sv_load(const uint8_t *b);                                  /* 1: loaded */
#endif
