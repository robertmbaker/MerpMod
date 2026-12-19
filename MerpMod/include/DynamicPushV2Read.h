/* A2TB000N read-only source descriptor; no source index other than a catalog ID. */
#ifndef DYNAMIC_PUSH_V2_READ_H
#define DYNAMIC_PUSH_V2_READ_H
#include "DynamicPush.h"

enum { PUSH2_KIND_F32, PUSH2_KIND_U8, PUSH2_KIND_U16 };
#define PUSH2_CTYPE_F32 float
#define PUSH2_CTYPE_U8 unsigned char
#define PUSH2_CTYPE_U16 unsigned short

typedef struct {
    const volatile void *address;
    unsigned short scale;
    unsigned char kind;
} Push2Source;

static inline __attribute__((always_inline)) short push2_read(const Push2Source *source)
{
    float v;
    switch (source->kind) {
    case PUSH2_KIND_F32: v = *(const volatile float *)source->address; break;
    case PUSH2_KIND_U8: v = *(const volatile unsigned char *)source->address; break;
    case PUSH2_KIND_U16: v = *(const volatile unsigned short *)source->address; break;
    default: return PUSH_INVALID;
    }
    return push_quantize(v, source->scale);
}
#endif
