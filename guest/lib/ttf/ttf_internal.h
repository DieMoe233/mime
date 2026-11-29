/* outline walker shared by the parser and the rasterizer. */
#ifndef MIME_LIB_TTF_INTERNAL_H
#define MIME_LIB_TTF_INTERNAL_H

#include "ttf.h"

/*
 * gets each contour's points in order, in font units with composite transforms applied, then end. off curve points are
 * the controls of quadratic curves. a postscript outline has cubic curves: a sink with cubic gets each one whole, from
 * the last point to x3, y3, and a sink without it gets quadratic curves close to it.
 */
typedef struct MimeTtfSink {
    void (*point)(void *ctx, float x, float y, bool on_curve);
    void (*end)(void *ctx);
    void *ctx;
    void (*cubic)(void *ctx, float x1, float y1, float x2, float y2, float x3, float y3);
} MimeTtfSink;

/* false on malformed data. */
bool mime_ttf_walk_outline(const MimeTtfFont *font, uint16_t glyph, const MimeTtfSink *sink);

/* cff.c: reads the CFF table of the font, and walks the charstring of a glyph. */
bool mime_cff_open(MimeTtfFont *font);
bool mime_cff_walk(const MimeTtfFont *font, uint16_t glyph, const MimeTtfSink *sink);

/* the glyf data of a glyph, empty for a blank glyph. false when out of range. */
bool mime_ttf_glyph_data(const MimeTtfFont *font, uint16_t glyph, MimeTtfTable *out);

/* walks the hinted outline: points in pixels, y up, relative to the glyph origin. false when hinting failed. */
bool mime_ttf_hint_walk(const MimeTtfHinter *hinter, uint16_t glyph, const MimeTtfSink *sink);

#endif
