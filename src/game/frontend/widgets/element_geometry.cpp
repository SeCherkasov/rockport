#include "game/frontend/widgets/element_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "core/hook.h"
#include <bit>
namespace nfs::frontend {
namespace {
using Number = math::Calculation;
using Word = unsigned __attribute__((may_alias));
unsigned Bits(const volatile float& v) { return *reinterpret_cast<const volatile Word*>(&v); }
void Raw(float* out, const volatile float& value) { *reinterpret_cast<volatile Word*>(out) = Bits(value); }
bool Centred(unsigned kind) { return kind == 1 || kind == 7 || kind == 9 || kind == 12; }
template<class Real> Number Round(Number v) { return math::RoundCalculation<Real>(v); }
// The register input has already passed FLD; the memory input has not.
template<class Real> Number MemoryResult(Number loaded, float memory, Number result) {
    result = Round<Real>(result);
#if defined(__x86_64__)
    if (std::isnan(loaded) && std::isnan(memory))
        return std::bit_cast<float>(math::SelectLoadedFloatNaN(
            std::bit_cast<unsigned>(math::StoreCalculation32(loaded)),
            std::bit_cast<unsigned>(memory),
            std::bit_cast<unsigned>(math::StoreCalculation32(result))));
#else
    (void)loaded; (void)memory;
#endif
    return result;
}
template<class Real> Number AddMemory(Number loaded, float memory) {
    return MemoryResult<Real>(loaded, memory, loaded + Number(memory));
}
template<class Real> Number ReverseSubtractMemory(Number loaded, float memory) {
    return MemoryResult<Real>(loaded, memory, Number(memory) - loaded);
}
template<class Real> Number MultiplyMemory(Number loaded, float memory) {
    return MemoryResult<Real>(loaded, memory, loaded * Number(memory));
}
template<class Real> Number Align(unsigned flags, float value, unsigned positive, unsigned negative) {
    if (flags & positive) return Round<Real>(Number(value) * -0.5);
    if (flags & negative) return -Number(value);
    return 0;
}
float Widest(FEngFont& font, FontTextRun text, unsigned flags) {
    float best = math::StoreCalculation32(font.MeasureRun(text, 0, 0, 0));
    unsigned index = 0;
    for (unsigned ch = text.text[index++]; ch; ch = text.text[index++]) {
        if ((flags & 0x20u) || (ch != 10 && ch != 94)) {
            const float candidate = math::StoreCalculation32(font.MeasureRun(text.Slice(index), 0, 0, 0));
            if (!(candidate < best || candidate == best)) best = candidate;
        }
    }
    return best;
}
template<class Real> void ReadPoint(ElementGeometry& e, float* x, float* y, bool far) {
    const unsigned kind = e.kind;
    if (!far && kind == 5) return;
    if (Centred(kind)) {
        const Number halfX = Round<Real>(Number(e.extent[0]) * 0.5);
        *x = math::StoreCalculation32(Round<Real>(far ? AddMemory<Real>(halfX, e.position[0]) : ReverseSubtractMemory<Real>(halfX, e.position[0])));
        const Number halfY = Round<Real>(Number(e.extent[1]) * 0.5);
        *y = math::StoreCalculation32(Round<Real>(far ? AddMemory<Real>(halfY, e.position[1]) : ReverseSubtractMemory<Real>(halfY, e.position[1])));
        return;
    }
    if (kind != 2) { Raw(x, e.position[0]); Raw(y, e.position[1]); return; }
    auto* const font = e.ownership.FindFont(e.fontKey);
    if (!font) return;
    unsigned short widened[0x400];
    const unsigned style = e.style;
    const unsigned short* text;
    if (!(style & 2u) && e.ownership.Translate(e.textKey, widened, sizeof widened)) text = widened;
    else text = e.text;
    const unsigned alignBefore = e.alignment;
    const FontTextRun run{text, e.ownership.TextAddressKey(text)};
    const float width = math::StoreCalculation32(MultiplyMemory<Real>(Number(Widest(*font, run, far ? 0 : style)), e.extent[0]));
    const float height = math::StoreCalculation32(MultiplyMemory<Real>(Number(FEngFont::MeasureBlock(font, text,
        e.lineAdvance, far ? 0 : style, far ? 0 : e.width, far ? 0 : (alignBefore >> 4) & 0xffffff01u)), e.extent[1]));
    const unsigned align = far ? e.alignment : alignBefore;
    Number across = AddMemory<Real>(Align<Real>(align, width, 1, 2), e.position[0]);
    if (far) across = AddMemory<Real>(across, width);
    *x = math::StoreCalculation32(across);
    Number down = AddMemory<Real>(Align<Real>(align, height, 4, 8), e.position[1]);
    if (far) down = AddMemory<Real>(down, height);
    *y = math::StoreCalculation32(down);
}
}
void ElementOrigin(ElementGeometry* e, float* x, float* y) {
    if (e) math::WithPrecision([&]<class Real>() { ReadPoint<Real>(*e, x, y, false); });
}
void ElementFarCorner(ElementGeometry* e, float* x, float* y) {
    if (e) math::WithPrecision([&]<class Real>() { ReadPoint<Real>(*e, x, y, true); });
}
void ElementExtent(ElementGeometry* e, float* x, float* y) {
    if (!e) return;
    math::WithPrecision([&]<class Real>() {
        if (Centred(e->kind)) { Raw(x, e->extent[0]); Raw(y, e->extent[1]); }
        else if (e->kind != 2) { *x = 0; *y = 0; }
        else {
            auto* const font = e->ownership.FindFont(e->fontKey);
            if (!font) return;
            const unsigned short* const text = e->text;
            *x = math::StoreCalculation32(MultiplyMemory<Real>(Number(Widest(*font, {text, e->ownership.TextAddressKey(text)}, 0)), e->extent[0]));
            *y = math::StoreCalculation32(MultiplyMemory<Real>(Number(FEngFont::MeasureBlock(font, text, e->lineAdvance, 0, 0, 0)), e->extent[1]));
        }
    });
}
void PlaceElementOrigin(ElementGeometry* e, float x, float y) {
    if (!e) return;
    math::WithPrecision([&]<class Real>() {
        unsigned point[]{Bits(e->position[0]), Bits(e->position[1]), Bits(e->position[2])};
        const float ex = e->extent[0], ey = e->extent[1];
        if (Centred(e->kind)) {
            point[0] = std::bit_cast<unsigned>(math::StoreCalculation32(AddMemory<Real>(Round<Real>(Number(ex) * 0.5), x)));
            point[1] = std::bit_cast<unsigned>(math::StoreCalculation32(AddMemory<Real>(Round<Real>(Number(ey) * 0.5), y)));
        } else if (e->kind == 2) {
            auto* const font = e->ownership.FindFont(e->fontKey);
            if (font) {
                const unsigned short* const text = e->text;
                const float width = math::StoreCalculation32(MultiplyMemory<Real>(Number(Widest(*font, {text, e->ownership.TextAddressKey(text)}, 0)), ex));
                const float height = math::StoreCalculation32(MultiplyMemory<Real>(Number(FEngFont::MeasureBlock(font, text, e->lineAdvance, 0, 0, 0)), ey));
                const unsigned align = e->alignment;
                point[0] = std::bit_cast<unsigned>(math::StoreCalculation32(ReverseSubtractMemory<Real>(Align<Real>(align, width, 1, 2), x)));
                point[1] = std::bit_cast<unsigned>(math::StoreCalculation32(ReverseSubtractMemory<Real>(Align<Real>(align, height, 4, 8), y)));
            }
        } else { point[0] = std::bit_cast<unsigned>(x); point[1] = std::bit_cast<unsigned>(y); }
        e->ownership.Publish(*e, point);
    });
}
void PostElementRecord(ElementGeometry* e, float x, float y) {
    if (!e) return;
    math::WithPrecision([&]<class Real>() {
        unsigned point[]{Bits(e->position[0]), Bits(e->position[1]), Bits(e->position[2])};
        if (Centred(e->kind)) {
            x = math::StoreCalculation32(ReverseSubtractMemory<Real>(Round<Real>(Number(e->extent[0]) * 0.5), x));
            y = math::StoreCalculation32(ReverseSubtractMemory<Real>(Round<Real>(Number(e->extent[1]) * 0.5), y));
        }
        point[0] = std::bit_cast<unsigned>(x); point[1] = std::bit_cast<unsigned>(y);
        e->ownership.Publish(*e, point);
    });
}
#if defined(__x86_64__)
NFS_BIND_CODE(0x00514fd0, ElementOrigin);
NFS_BIND_CODE(0x00515140, ElementFarCorner);
NFS_BIND_CODE(0x00515520, ElementExtent);
NFS_BIND_CODE(0x00524cc0, PlaceElementOrigin);
NFS_BIND_CODE(0x00524e20, PostElementRecord);
#endif
} // namespace nfs::frontend
