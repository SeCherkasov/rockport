#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/widgets/ui_widget_menu_item.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);
void PlaceElementOrigin_524cc0(void* element, float across, float down);
void PlaceElementCentre_525050(void* element, float across, float down);

namespace {

long double Wide(unsigned word) {
    long double result;
    __asm__ volatile("flds %1" : "=t"(result) : "m"(word) : "memory");
    return result;
}

unsigned RoundWord(long double value) {
    unsigned word;
    __asm__ volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    return word;
}

long double HalfHeight(volatile float& height) {
    long double result;
    const auto* const half =
        reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
    __asm__ volatile("flds %1\n\tfmuls %2"
                     : "=t"(result)
                     : "m"(height), "m"(*half)
                     : "memory");
    return result;
}

// Preserve the native raw stack words, including a NaN in the untouched axis.
void PlaceOrigin(void* element, unsigned first, unsigned second) {
    using RawPair = void(void*, unsigned, unsigned);
    reinterpret_cast<RawPair*>(&PlaceElementOrigin_524cc0)(
        element, first, second);
}

void PlaceCentre(void* element, unsigned first, unsigned second) {
    using RawPair = void(void*, unsigned, unsigned);
    reinterpret_cast<RawPair*>(&PlaceElementCentre_525050)(
        element, first, second);
}

}  // namespace

void FEToggleWidget::SetOriginX(unsigned valueWord) {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    const long double old = fields->originX;
    const long double track = fields->trackX;
    const long double delta = track - old;
    void* const frame = fields->frame;
    const long double moved = delta + Wide(valueWord);
    fields->originXWord = valueWord;
    fields->trackXWord = RoundWord(moved);
    if (frame == nullptr) {
        return;
    }
    const unsigned inset = fields->insetXWord;
    float first;
    float second;
    ElementOrigin_514fd0(frame, &first, &second);
    const long double incoming = Wide(valueWord);
    const long double anchor = Wide(inset);
    const unsigned across = RoundWord(incoming - anchor);
    PlaceOrigin(frame, across, __builtin_bit_cast(unsigned, second));
}

void FEToggleWidget::SetOriginY(unsigned valueWord) {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    const long double old = fields->originY;
    const long double track = fields->trackY;
    const long double delta = track - old;
    void* const frame = fields->frame;
    const long double moved = delta + Wide(valueWord);
    fields->originYWord = valueWord;
    fields->trackYWord = RoundWord(moved);
    if (frame == nullptr) {
        return;
    }
    const unsigned inset = fields->insetYWord;
    float first;
    float second;
    ElementOrigin_514fd0(frame, &first, &second);
    const long double incoming = Wide(valueWord);
    const long double anchor = Wide(inset);
    const unsigned down = RoundWord(incoming - anchor);
    PlaceOrigin(frame, __builtin_bit_cast(unsigned, first), down);
}

void FEToggleWidget::SetOrigin(const unsigned* pair) {
    using Word __attribute__((may_alias)) = unsigned;
    const auto* const words = reinterpret_cast<const volatile Word*>(pair);
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    using Setter = void NFS_THISCALL(void*, unsigned);
    const unsigned first = words[0];
    const unsigned firstTable = fields->table;
    auto* const setFirst =
        *reinterpret_cast<Setter* const volatile*>(firstTable + 0x30);
    setFirst(this, first);
    const unsigned second = words[1];
    const unsigned secondTable = fields->table;
    auto* const setSecond =
        *reinterpret_cast<Setter* const volatile*>(secondTable + 0x34);
    setSecond(this, second);
}

void FEToggleWidget::Position() {
    reinterpret_cast<UIWidgetMenuItem*>(this)->Layout();
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    float low;
    float high;
    ElementExtent_515520(fields->firstEndCap, &high, &low);
    ElementExtent_515520(fields->secondEndCap, &low, &high);

    const long double firstHalf = HalfHeight(fields->primaryHeight);
    const unsigned firstX = fields->trackXWord;
    void* const firstCap = fields->firstEndCap;
    const unsigned firstY = RoundWord(firstHalf + fields->trackY);
    PlaceCentre(firstCap, firstX, firstY);

    const long double secondHalf = HalfHeight(fields->primaryHeight);
    void* const secondCap = fields->secondEndCap;
    const unsigned secondY = RoundWord(secondHalf + fields->trackY);
    const long double width = fields->trackWidth;
    const unsigned secondX = RoundWord(width + fields->trackX);
    PlaceCentre(secondCap, secondX, secondY);
}

}  // namespace nfs::frontend
