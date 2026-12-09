#pragma once
#include "game/frontend/text/fengfont.h"
namespace nfs::frontend {
struct FontTextureExtent {short across,down;};
struct FontGlyphQuad {float across,down,farAcross,farDown,depth,left,top,right,bottom;};
// Required render services; all pointers retain their native width.
struct FontGlyphOutput {
    void* context;
    unsigned* transform;
    FontTextureExtent (*textureExtent)(void*,const FEngFont&);
    void* (*addPolygon)(void*,const FontGlyphQuad&,const unsigned* colours,void* trailing);
    void (*close)(void*);
};
struct FontGlyphLayout {
    const volatile unsigned& style;
    const volatile unsigned& flags;
    const volatile int& lineAdvance;
    const volatile unsigned& width;
};
void* DrawFontGlyph(FEngFont&,const void* glyph,const volatile float& across,
                   const volatile float& down,const unsigned* colours,FontGlyphOutput&,void* trailing);
void DrawFontGlyphRun(FEngFont&,const int* colours,FontTextRun,FontGlyphLayout&,
                      const unsigned* transform,FontGlyphOutput&,void* trailing);
} // namespace nfs::frontend
