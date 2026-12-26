/* GPL-3.0-or-later. Staged A2TB000N layout; no address-bearing commands. */
#ifndef DYNAMIC_PUSH_V2_H
#define DYNAMIC_PUSH_V2_H
#include "PushV2Catalog.h"

#define PUSH2_LEASE 2000u
#define PUSH2_STAGE 2000u
#define PUSH2_ACTIVE 0x80u
/* Three channels a frame. The beacon tag tells the host which frame indices
 * this build uses: 0x83 = 6 fast + 16 slow frames, 0x82 = the older 4 + 16. */
#define PUSH2_FAST_FRAMES 6u
#define PUSH2_BEACON_TAG 0x83u
#define PUSH2_INLINE static inline __attribute__((always_inline))

/* seq: bits 0-4 are the sequence number, bits 5-7 how many ticks sending is late. */
typedef struct { unsigned char token, mode, phase, seq; } PushV2;
typedef union { unsigned long alignment; PushV2 v; } PushV2Storage;

/* No variable shift counts here: SH-2e compiles them to libgcc helper calls
   (___ashlsi3/___lshrsi3) whose pool literals keep link addresses (0x07001000+) and
   the pocket/SharpTune relocation never moves the helper bodies -> dangling jsr into
   aliased data (proven B2 failure, bench CRASH@001000). Branch/table forms only;
   keep it that way. This header is included everywhere via EcuHacks.h, so use
   macros, never file-scope data tables (per-TU statics bloat every object). */
/* for 8-bit v and d >= 0: (v) >= (1u << (d)); exact for d <= 8, and d >= 9 cannot
   occur here because i*8+8 > allowed_ids bounds d < 8. */
#define PUSH2_SH_OVER(v, d) \
    ((d) == 0 ? 1 : (d) == 1 ? ((v) & 0xFE) : (d) == 2 ? ((v) & 0xFC) : \
     (d) == 3 ? ((v) & 0xF8) : (d) == 4 ? ((v) & 0xF0) : (d) == 5 ? ((v) & 0xE0) : \
     (d) == 6 ? ((v) & 0xC0) : (d) == 7 ? ((v) & 0x80) : 0)
/* k < 4 */
#define PUSH2_CHUNK_BIT(k) ((k) == 0 ? 1u : (k) == 1 ? 2u : (k) == 2 ? 4u : 8u)

PUSH2_INLINE int push2_layout(const unsigned char *b, const unsigned short *off, unsigned int allowed_ids)
{
    unsigned int i, a, z, fast = 0, slow = 0;
    for (i = 0; i < 8; ++i) {
        a = b[off[i]];
        z = b[off[i + 8]];
        if (a & z) return 0;
        if ((a | z) && i * 8 + 8 > allowed_ids &&
            (i * 8 >= allowed_ids || PUSH2_SH_OVER(a | z, allowed_ids - i * 8))) return 0;
        while (a) { a &= a - 1; ++fast; }
        while (z) { z &= z - 1; ++slow; }
    }
    return fast <= PUSH2_FAST_FRAMES * 3 && slow <= 48 && (fast | slow);
}

PUSH2_INLINE int push2_command(PushV2 *s, unsigned short *stage, unsigned short *left,
    const unsigned char *cmd, unsigned char *b, const unsigned short *off, unsigned int allowed_ids)
{
    unsigned int i, j, bit;
    unsigned long crc, key;
    if (cmd[1] >= 64 || cmd[3]) return 0;
    key = ((unsigned long)cmd[4] << 24) | ((unsigned long)cmd[5] << 16) |
          ((unsigned long)cmd[6] << 8) | cmd[7];
    if (s->mode == PUSH2_ACTIVE) {
        if (s->token != cmd[1] || cmd[2] || key != PUSH_V2_CATALOG_KEY) return 0;
        if (cmd[0] == 0xd9) { *left = PUSH2_LEASE; return 1; }
        if (cmd[0] == 0xda) { *left = 0; s->mode = 0; return 1; }
        return 0;
    }
    if (cmd[0] == 0xd6 && !cmd[2] && key == PUSH_V2_CATALOG_KEY) {
        if (*stage) return s->token == cmd[1]; /* idempotent, no deadline extension */
        s->token = cmd[1]; s->mode = 0; *stage = PUSH2_STAGE; return 1;
    }
    if (!*stage || s->token != cmd[1]) return 0;
    if (cmd[0] == 0xda && !cmd[2] && key == PUSH_V2_CATALOG_KEY) {
        *stage = 0; s->mode = 0; return 1;
    }
    if (cmd[0] == 0xd7 && cmd[2] < 4) {
        i = cmd[2] * 4; bit = PUSH2_CHUNK_BIT(cmd[2]); /* guarded cmd[2] < 4 */
        for (j = 0; j < 4; ++j) {
            if (!(s->mode & bit)) b[off[i+j]] = cmd[4+j];
            else if (b[off[i+j]] != cmd[4+j]) { *stage = 0; s->mode = 0; return 0; }
        }
        s->mode |= bit;
        return 1;
    }
    if (cmd[0] != 0xd8 || cmd[2]) return 0;
    *stage = 0; /* Incomplete, invalid and successful commits all consume staging. */
    if (s->mode != 15 || !push2_layout(b, off, allowed_ids)) return 0;
    crc = 0xffffffffUL;
    for (i = 0; i < 16; ++i) {
        crc ^= b[off[i]];
        for (j = 0; j < 8; ++j) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320UL : 0);
    }
    if ((crc ^ 0xffffffffUL) != key) return 0;
    s->phase = s->seq = 0;
    s->mode = PUSH2_ACTIVE;
    *left = PUSH2_LEASE;
    return 1;
}

/* Six fast slots per 10 ticks; four slow slots in each of the first four cycles
 * per 50 ticks. At most one frame a tick. If the mailbox is still busy, the frame
 * waits for the next tick and later frames follow in order; slots without a frame
 * make up the time. Only when already 7 ticks late is a frame dropped. */
/* busy: nonzero while the mailbox is pending. Pass the masked register, not !x: the
 * compiler turns that into a shift helper call (see the note on shifts above). */
PUSH2_INLINE int push2_step(PushV2 *s, unsigned short *left, unsigned int busy,
    volatile unsigned char *out, short (*reader)(unsigned char),
    const unsigned char *b, const unsigned short *off)
{
    unsigned int slot, cycle, i, bit, mask, n, index, skip, seq, late;
    const unsigned short *o;
    unsigned char id[3];
    short raw;
    if (!*left) return 0;
    --*left;
    for (;;) {
        slot = s->phase & 15;
        cycle = s->phase >> 4;
        seq = s->seq & 31;
        late = s->seq >> 5;
        index = n = 0;
        if (cycle != 4 || slot < PUSH2_FAST_FRAMES) {
            index = slot < PUSH2_FAST_FRAMES ? slot : cycle * 4 + slot;
            skip = (slot < PUSH2_FAST_FRAMES ? slot : index - PUSH2_FAST_FRAMES) * 3;
            o = off + (slot < PUSH2_FAST_FRAMES ? 0 : 8);
            for (i = 0; i < 8 && n < 3; ++i) {
                mask = b[o[i]];
                for (bit = 0; mask && n < 3; ++bit, mask >>= 1) {
                    if (!(mask & 1)) continue;
                    if (skip) --skip;
                    else id[n++] = i * 8 + bit + 1;
                }
            }
        }
        if (n && busy && late < 7) {
            s->seq += 32;
            return 0;
        }
        if (slot == 9) {
            s->phase = cycle == 4 ? 0 : (cycle + 1) << 4;
            s->seq = (late << 5) | ((seq + 1) & 31);
        } else ++s->phase;
        if (n) break;
        if (!late) return 0;
        s->seq -= 32; /* skip the empty slot */
    }
    if (busy) return 0;
    out[0] = (index << 3) | (s->token >> 3);
    out[1] = (s->token << 5) | seq;
    for (i = 0; i < 3; ++i) {
        raw = i < n ? reader(id[i]) : (short)0x8000;
        out[2 + i*2] = (unsigned short)raw >> 8;
        out[3 + i*2] = raw;
    }
    return 1;
}
#endif
