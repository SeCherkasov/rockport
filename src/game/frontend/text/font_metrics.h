#pragma once
#include "game/frontend/text/fengfont.h"
namespace nfs::frontend {
const void* FindFontGlyph(const void* resource,unsigned code);
int FontKerning(const void* resource,const void* glyph,unsigned code);
unsigned RemapFontCharacter(unsigned code);
} // namespace nfs::frontend
