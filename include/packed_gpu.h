#ifndef PACKED_GPU_H
#define PACKED_GPU_H

#include <sys/types.h>
#include <libgpu.h>

/* Word transfers to GPU packets. XY and UV pairs are little-endian; the
 * upper halves of the last two UV words are not written by the drawers. */
typedef union PackedColor {
    CVECTOR c;
    u_long word;
} PackedColor;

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
        u_long xy0, uv0Word;
        u_long xy1, uv1Word;
        u_long xy2, uv2Word;
        u_long xy3, uv3Word;
    } uvWords;
    struct {
        u_long tag, colorCode;
        u_long xy0;
        u_short uv0, clut;
        u_long xy1;
        u_short uv1, tpage;
    } texture;
} PackedFT4;

typedef union PackedFT3 {
    POLY_FT3 poly;
    struct {
        u_long tag, colorCode;
        u_long xy0, uvClut;
        u_long xy1, uvTpage;
        u_long xy2, uv2Word;
    } words;
    struct {
        u_long tag;
        CVECTOR color;
        u_long xy0;
        u_short uv0, clut;
        u_long xy1;
        u_short uv1, tpage;
        u_long xy2;
        u_short uv2, pad1;
    } fields;
} PackedFT3;

typedef union PackedGT3 {
    POLY_GT3 poly;
    struct {
        u_long tag, color0, xy0, uvClut;
        u_long color1, xy1, uvTpage;
        u_long color2, xy2, uv2Word;
    } words;
    struct {
        u_long tag, color0, xy0;
        u_short uv0, clut;
        u_long color1, xy1;
        u_short uv1, tpage;
        u_long color2, xy2;
        u_short uv2, pad2;
    } texture;
} PackedGT3;

typedef union PackedGT4 {
    POLY_GT4 poly;
    struct {
        u_long tag, color0, xy0, uvClut;
        u_long color1, xy1, uvTpage;
        u_long color2, xy2, uv2Word;
        u_long color3, xy3, uv3Word;
    } words;
    struct {
        u_long tag, color0, xy0;
        u_short uv0, clut;
        u_long color1, xy1;
        u_short uv1, tpage;
        u_long color2, xy2;
        u_short uv2, pad2;
        u_long color3, xy3;
        u_short uv3, pad3;
    } texture;
} PackedGT4;

typedef union PackedG4 {
    POLY_G4 poly;
    struct {
        u_long tag, color0, xy0;
        u_long color1, xy1;
        u_long color2, xy2;
        u_long color3, xy3;
    } words;
} PackedG4;

typedef union PackedF4 {
    POLY_F4 poly;
    struct {
        u_long tag, colorCode;
        u_long xy0, xy1, xy2, xy3;
    } words;
    struct {
        u_long tag;
        CVECTOR color;
        u_long xy0, xy1, xy2, xy3;
    } fields;
} PackedF4;

typedef union PackedF3 {
    POLY_F3 poly;
    struct {
        u_long tag;
        CVECTOR color;
        u_long xy0, xy1, xy2;
    } fields;
} PackedF3;

typedef union PackedLineF2 {
    LINE_F2 line;
    struct {
        u_long tag;
        CVECTOR color;
        u_long xy0, xy1;
    } fields;
} PackedLineF2;

typedef union PackedLineG2 {
    LINE_G2 line;
    struct {
        u_long tag, colorCode, xy0, endColor, xy1;
    } words;
} PackedLineG2;

typedef union PackedSprt {
    SPRT sprt;
    struct {
        u_long tag, colorCode, xy0, uvClut, wh;
    } words;
} PackedSprt;

#endif
