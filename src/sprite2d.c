/* Textured rectangle lists: groups sharing one 16-byte GlyphTexture, followed by a
 * 32-bit count (bit 31 marks the last group) and count (x, y, width, height) rectangles. */
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "display_buffer.h"
#include "globals.h"
#include "main.h"
#include "packet_build.h"
#include "packed_gpu.h"
#include "sprite2d.h"

/* The four words of GlyphTexture, in packet copy order. */
typedef struct GlyphWords {
    u_long colorCode, uvClut, uvTpage;
    int uv23;
} GlyphWords;

#define SET_GLYPH_TEXTURE(packet, texture) {                \
    setlen(packet, 9);                                      \
    (packet)->words.colorCode = (texture)->colorCode;       \
    (packet)->words.uvClut = (texture)->uvClut;             \
    (packet)->words.uvTpage = (texture)->uvTpage;           \
    (packet)->words.uv2 = (texture)->uv23;                  \
    (packet)->words.uv3 = (texture)->uv23 >> 16;            \
}

#ifdef VERSION_JP
/* DrawTexturedRectList at the list's own coordinates, linked at the head of the ordering table.
 * Nothing calls it. */
static void DrawTexturedRectListAtOrigin(short *list)
{
    PackedFT4 *next = gPacketCursor;
    PackedFT4 *packet;
    GlyphWords *texture;
    int lastGroup = 0;
    int count;
    int rectX, rectY, width, height;
    unsigned int left, right, top, bottom;

    do {
        texture = (GlyphWords *)list;
        list += sizeof(*texture) / sizeof(*list);
        count = *(int *)(void *)list;
        list += sizeof(count) / sizeof(*list);
        if (count < 0) {
            count &= ~TEXTURED_RECT_LAST_GROUP;
            lastGroup = 1;
        }

        while (--count != -1) {
            packet = next;
            SET_GLYPH_TEXTURE(packet, texture);

            rectX = *list++;
            rectY = *list++;
            width = *list++;
            height = *list;
            list++;

            left = rectX & 0xffff;
            top = (unsigned int)rectY << 16;
            packet->words.xy0 = left | top;
            right = (rectX + width) & 0xffff;
            packet->words.xy1 = right | top;
            bottom = (unsigned int)(rectY + height) << 16;
            packet->words.xy2 = left | bottom;
            packet->words.xy3 = right | bottom;

            AddPrim(gCurrentOt, packet);
            ++next;
        }
    } while (!lastGroup);
    gPacketCursor = next;
}
#endif

void DrawTexturedRectList(void *list, int xOffset, int yOffset, int layer)
{
    PackedFT4 *next = gPacketCursor;
    PackedFT4 *packet;
    GlyphWords *texture;
    int lastGroup = 0;
    int count;
    int rectX, rectY, width, height;
    unsigned int left, right, top, bottom;

    do {
        texture = list;
        list = texture + 1;
        count = *(int *)(void *)list;
        list = (int *)list + 1;
        if (count < 0) {
            count &= ~TEXTURED_RECT_LAST_GROUP;
            lastGroup = 1;
        }

        while (--count != -1) {
            packet = next;
            SET_GLYPH_TEXTURE(packet, texture);

            rectX = *(short *)list;
            list = (short *)list + 1;
            rectY = *(short *)list;
            list = (short *)list + 1;
            width = *(short *)list;
            list = (short *)list + 1;
            height = *(short *)list;
            list = (short *)list + 1;
            rectX += xOffset;
            rectY += yOffset;

            left = rectX & 0xffff;
            top = (unsigned int)rectY << 16;
            packet->words.xy0 = left | top;
            right = (rectX + width) & 0xffff;
            packet->words.xy1 = right | top;
            bottom = (unsigned int)(rectY + height) << 16;
            packet->words.xy2 = left | bottom;
            packet->words.xy3 = right | bottom;

            ++next;
            AddPrim(gCurrentOt + layer, packet);
        }
    } while (!lastGroup);
    gPacketCursor = next;
}

static PackedFT4 gImmediateRectPackets[8]; /* drawn at once with DrawPrim, so reused each list */

void DrawTexturedRectListImmediate(void *list, int xOffset, int yOffset)
{
    PackedFT4 *packet;
    GlyphWords *texture;
    int lastGroup;
    int count;
    int rectX, rectY, width, height;
    unsigned int left, right, top, bottom;

    DrawSync(0);
    packet = gImmediateRectPackets;
    lastGroup = 0;
    do {
        texture = list;
        list = texture + 1;
        count = *(int *)(void *)list;
        list = (int *)list + 1;
        if (count < 0) {
            count &= ~TEXTURED_RECT_LAST_GROUP;
            lastGroup = 1;
        }

        while (--count != -1) {
            SET_GLYPH_TEXTURE(packet, texture);

            rectX = *(short *)list;
            list = (short *)list + 1;
            rectY = *(short *)list;
            list = (short *)list + 1;
            width = *(short *)list;
            list = (short *)list + 1;
            height = *(short *)list;
            list = (short *)list + 1;
            rectX += xOffset;
            rectY += yOffset;

            left = rectX & 0xffff;
            top = (unsigned int)rectY << 16;
            right = (rectX + width) & 0xffff;
            bottom = (unsigned int)(rectY + height) << 16;
            packet->words.xy0 = left | top;
            packet->words.xy1 = right | top;
            packet->words.xy2 = left | bottom;
            packet->words.xy3 = right | bottom;

            DrawPrim(packet);
            ++packet;
        }
    } while (!lastGroup);
    DrawSync(0);
}
