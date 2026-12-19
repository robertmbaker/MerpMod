/* GPL-3.0-or-later. RLiveTuner dynamic push v1; no address-bearing messages. */
#ifndef DYNAMIC_PUSH_H
#define DYNAMIC_PUSH_H

#define PUSH_REQUEST_ID 0x642
#define PUSH_DATA_ID 0x643
#define PUSH_RX_SLOT 10
#define PUSH_TX_SLOT 11
#define PUSH_RX_MB 29
#define PUSH_TX_MB 30
#define PUSH_PERIOD 10u
#define PUSH_LEASE 2000u
#define PUSH_BEACON_PERIOD 250u
#define PUSH_CAPABILITY {0xD0, 'R', 'L', 'T', 1, 0xFF, 2, PUSH_PERIOD}
#define PUSH_INVALID (-32768)

static inline __attribute__((always_inline)) int push_select(const unsigned char request[8], unsigned short *selection, unsigned short *ticks)
{
    unsigned char a = request[2], b = request[3];
    unsigned short next;
    if (request[0] != 0xD1 || request[4] || request[5] || request[6] || request[7] ||
        a > 8 || b > 8 || (b && (!a || a == b))) return 0;
    next = ((unsigned short)request[1] << 8) | (a << 4) | b;
    if (a) {
        /* Preserve the cadence phase for renewals of the same selection. */
        *ticks = PUSH_LEASE - PUSH_PERIOD + (*selection == next ? *ticks % PUSH_PERIOD : 0);
        *selection = next;
    } else {
        *selection = 0;
        *ticks = 0;
    }
    return 1;
}

static inline __attribute__((always_inline)) short push_quantize(float value, float multiplier)
{
    float v = value * multiplier;
    if (!(v >= -32767.0f && v <= 32767.0f)) return PUSH_INVALID;
    return (short)(v < 0 ? v - 0.5f : v + 0.5f);
}

static inline __attribute__((always_inline)) void push_sample(volatile unsigned char *out, unsigned short selection, short a, short b)
{
    out[0] = 0xD2;
    out[1] = (unsigned char)(selection >> 8);
    out[2] = (selection >> 4) & 0x0F;
    out[3] = (unsigned short)a >> 8;
    out[4] = (unsigned char)a;
    out[5] = selection & 0x0F;
    out[6] = (unsigned short)b >> 8;
    out[7] = (unsigned char)b;
}

#endif
