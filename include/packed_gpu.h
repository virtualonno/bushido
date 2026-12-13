#ifndef PACKED_GPU_H
#define PACKED_GPU_H

#include <sys/types.h>
#include <libgpu.h>

/* Word transfers to GPU packets. XY and UV pairs are little-endian; the
 * upper halves of the last two UV words are not written by the drawers. */
typedef union PackedFT4 {
    POLY_FT4 poly;
    struct {
        u_long tag, colorCode;
        u_long xy0, uvClut;
        u_long xy1, uvTpage;
        u_long xy2;
        u_short uv2, uv2High;
        u_long xy3;
        u_short uv3, uv3High;
    } words;
    struct {
        u_long tag, colorCode;
        u_long xy0;
        u_short uv0, clut;
        u_long xy1;
        u_short uv1, tpage;
    } texture;
} PackedFT4;

typedef union PackedLineG2 {
    LINE_G2 line;
    struct {
        u_long tag, colorCode, xy0, endColor, xy1;
    } words;
} PackedLineG2;

#endif
