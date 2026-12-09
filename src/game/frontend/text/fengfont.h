#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/math/calculation.h"
#include "game/frontend/text/font_text_run.h"

namespace nfs::frontend {
// Runtime font; offsets and glyph-resource records remain 32-bit on i686.
struct __attribute__((may_alias)) FEngFont {
#if defined(__i386__)
    unsigned char unk_0[8];
#endif
    void* volatile texture;
    const unsigned char* volatile glyphResource;
#if defined(__i386__)
    unsigned char unk_10[0x14];
#endif
    union { float lineHeight; float field_24; };
    float baseline;
    float lineAdvanceScale;

    const void* FindGlyph(unsigned code) const;
    int Kerning(const void* glyph,unsigned previous) const;
    math::Calculation CharacterWidth(unsigned code,unsigned previous,unsigned style) const;
    math::Calculation MeasureRun(FontTextRun text,unsigned style,unsigned width,unsigned char cut) const;
    float MeasureWord(const unsigned short* text,unsigned style) const;
#if defined(__i386__)
    static float NFS_THISCALL __attribute__((naked, noipa)) MeasureBlock(
        FEngFont*, const unsigned short*, int lineAdvance, unsigned style,
        unsigned width, unsigned wrapping);
#else
    static float MeasureBlock(FEngFont*,const unsigned short*,int lineAdvance,
                              unsigned style,unsigned width,unsigned wrapping);
#endif
private:
#if defined(__i386__)
    friend struct FEngFontBlockEntries;
    struct BlockState {
        unsigned char unk_0[2];
        unsigned char broken;
        unsigned char pending;
        float height;
        float lineWidth;
        unsigned previous;
        unsigned widthScratch;
    };
    static_assert(offsetof(BlockState, height) == 4);
    static_assert(offsetof(BlockState, lineWidth) == 8);
    static_assert(offsetof(BlockState, previous) == 12);
    static_assert(offsetof(BlockState, widthScratch) == 0x10);
    const void* ProbeBlockGlyph(unsigned code);
    float MeasureBlockArguments(volatile unsigned* words, volatile BlockState* state,
                                unsigned firstCharacter);
#endif
};
#if defined(__i386__)
static_assert(offsetof(FEngFont, texture) == 8);
static_assert(offsetof(FEngFont, glyphResource) == 0xc);
static_assert(offsetof(FEngFont, lineHeight) == 0x24);
static_assert(offsetof(FEngFont, baseline) == 0x28);
static_assert(offsetof(FEngFont, lineAdvanceScale) == 0x2c);
#endif
} // namespace nfs::frontend
