#if defined(__x86_64__)
#include "game/frontend/text/fengfont.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::frontend {
float FEngFont::MeasureBlock(FEngFont* font,const unsigned short* text,int lineAdvance,
                             unsigned style,unsigned width,unsigned wrapping) {
    if(text==nullptr) return 0;
    return math::WithPrecision([&]<class Real>() -> float {
        bool pending=true;
        float height=0,lineWidth=0;
        unsigned previous=0;
        for(const unsigned short* cursor=text;*static_cast<const volatile unsigned short*>(cursor)!=0;++cursor) {
            const unsigned unit=*static_cast<const volatile unsigned short*>(cursor);
            bool lineBreak=unit==10||unit==94;
            if(!lineBreak&&unit!=13) {
                if(font->FindGlyph(static_cast<unsigned char>(unit))!=nullptr) pending=true;
                if(static_cast<unsigned char>(wrapping)!=0&&width!=0) {
                    if(unit==32) {
                        const math::Calculation reach=math::RoundCalculation<Real>(font->MeasureWord(cursor,style)+math::Calculation(lineWidth));
                        math::Calculation room=static_cast<int>(width);
                        if(static_cast<int>(width)<0) room=math::RoundCalculation<Real>(room+4294967296.0);
                        if(room<reach) lineBreak=true;
                    }
                    lineWidth=math::StoreCalculation32(math::RoundCalculation<Real>(font->CharacterWidth(unit,previous,style)+lineWidth));
                }
            }
            if(lineBreak) {
                lineWidth=0;pending=false;
                const auto raised=math::RoundCalculation<Real>(math::Calculation(lineAdvance)+height);
                height=math::StoreCalculation32(math::RoundCalculation<Real>(raised+static_cast<volatile FEngFont*>(font)->lineHeight));
            }
            previous=unit;
        }
        if(pending) height=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(height)+static_cast<volatile FEngFont*>(font)->lineHeight));
        return height;
    });
}
} // namespace nfs::frontend
#else
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/text/fengfont.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) GlyphDirectory {
    unsigned char unk_0[0xa];
    unsigned short count;
    unsigned flags;
    unsigned unk_10;
    unsigned tableOffset;
};
static_assert(offsetof(GlyphDirectory, count) == 0xa);
static_assert(offsetof(GlyphDirectory, tableOffset) == 0x14);
using FindGlyphFn = void*(unsigned, const void*, unsigned, unsigned);
using MeasureWordFn = long double NFS_THISCALL(void*, const unsigned short*, unsigned);
using CharacterAdvance = long double NFS_THISCALL(void*, unsigned, unsigned, unsigned);
const unsigned short* Text(unsigned word) { return reinterpret_cast<const unsigned short*>(word); }
unsigned Unit(const unsigned short* at) { return *static_cast<const volatile unsigned short*>(at); }
bool __attribute__((always_inline)) inline Overflows(long double word, const volatile float& line,
                                                    unsigned width, volatile unsigned& scratch) {
    unsigned short status;
    // Keep the word reply extended through the unsigned-width comparison.
    asm volatile(
        "fadds %[line]\n\tmovl %[bits],%[scratch]\n\tfildl %[scratch]\n\t"
        "testl %[bits],%[bits]\n\tjns 1f\n\t"
        "fadds %[bias]\n\t1: fcompp\n\tfnstsw %%ax"
        : "=a"(status), [scratch] "=m"(scratch)
        : "t"(word), [line] "m"(line),
          [bits] "r"(width), [bias] "m"((*reinterpret_cast<const float*>(NFS_AT(sharedUnsigned32WrapFloat))))
        : "st", "cc", "memory");
    return (status & 0x500u) == 0x100u;
}
void __attribute__((always_inline)) inline AccumulateAdvance(
    const long double advance, volatile float& line) {
    asm volatile("fadds %0\n\tfstps %0" : "+m"(line) : "t"(advance) : "st", "memory");
}
void RaiseLine(const volatile unsigned& lineAdvance, volatile float& total,
               const volatile float& height) {
    asm volatile("fildl %1\n\tfadds %0\n\tfadds %2\n\tfstps %0"
        : "+m"(total) : "m"(lineAdvance), "m"(height) : "st", "memory");
}
void FinishLine(volatile float& total, const volatile float& height) {
    asm volatile("flds %0\n\tfadds %1\n\tfstps %0"
        : "+m"(total) : "m"(height) : "st", "memory");
}
}
const void* FEngFont::ProbeBlockGlyph(unsigned code) {
    const auto* directory = reinterpret_cast<const volatile GlyphDirectory*>(glyphResource);
    const unsigned offset = directory->tableOffset;
    const unsigned table = reinterpret_cast<unsigned>(directory) + offset;
    const unsigned flags = directory->flags;
    const unsigned count = directory->count;
    const unsigned stride = (flags & 0x40000u) != 0 ? 0x10u : 0xcu;
    const int slot = static_cast<int>(code) - 0x20;
    if (slot < static_cast<int>(count)) {
        const unsigned address = table + static_cast<unsigned>(slot) * stride;
        if (*reinterpret_cast<const volatile unsigned short*>(address) == code)
            return reinterpret_cast<const void*>(address);
    }
    return CodeAt<FindGlyphFn>(0x7e88f0)(code, reinterpret_cast<const void*>(table), count, stride);
}
float FEngFont::MeasureBlockArguments(volatile unsigned* words,
    volatile BlockState* state, unsigned character) {
    auto* const font = static_cast<volatile FEngFont*>(this);
    while (static_cast<unsigned short>(character) != 0) {
        const unsigned short unit = static_cast<unsigned short>(character);
        bool lineBreak = unit == 0xa || unit == 0x5e;
        if (!lineBreak && unit != 0xd) {
            if (ProbeBlockGlyph(static_cast<unsigned char>(unit)) != nullptr) state->pending = 1;
            const unsigned wrapping = *reinterpret_cast<const volatile unsigned char*>(words + 4);
            if (wrapping != 0) {
                const unsigned width = words[3];
                if (width != 0) {
                    if (unit == 0x20) {
                        const unsigned style = words[2];
                        const unsigned before = words[0] - 2u;
                        const long double word = CodeAt<MeasureWordFn>(0x591f60)(this, Text(before), style);
                        if (Overflows(word, state->lineWidth, width, state->widthScratch)) state->broken = 1;
                    }
                    const unsigned style = words[2];
                    const unsigned previous = state->previous;
                    const long double advance = CodeAt<CharacterAdvance>(0x586050)(this,
                        character, previous, style);
                    AccumulateAdvance(advance, state->lineWidth);
                }
            }
            if (state->broken == 1) lineBreak = true;
        }
        if (lineBreak) {
            state->broken = 0;
            state->lineWidth = 0.0f;
            state->pending = 0;
            RaiseLine(words[1], state->height, font->lineHeight);
        }
        const unsigned next = words[0];
        state->previous = character;
        character = Unit(Text(next));
        words[0] = next + 2u;
    }
    if (state->pending != 0) FinishLine(state->height, font->lineHeight);
    return state->height;
}
}  // namespace nfs::frontend

#endif
