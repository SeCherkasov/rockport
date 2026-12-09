#pragma once

namespace nfs::frontend {

struct FontStylePreset {
    unsigned key;
    unsigned firstBits;
    unsigned secondBits;
};
static_assert(sizeof(FontStylePreset) == 0xc);

FontStylePreset* FindFontStylePreset(unsigned key);

}  // namespace nfs::frontend
