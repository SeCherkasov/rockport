#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widgets/fe_slider_widget.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);

namespace {
long double Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
}

float Narrow(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}

unsigned Bits(float value) {
    return __builtin_bit_cast(unsigned, value);
}

float Value(unsigned word) {
    return __builtin_bit_cast(float, word);
}

void PlaceCentre(void* element, unsigned across, unsigned down) {
    using Place = void(void*, unsigned, unsigned);
    ::nfs::CodeAt<Place>(0x00525050u)(element, across, down);
}
}  // namespace

void FESliderWidget::Position() {
    volatile FESliderWidget* const fields = this;
    const long double halfHeight = fields->knobHeight * Half();
    void* const placedKnob = fields->knob;
    const auto* const knobWords =
        static_cast<const volatile unsigned*>(placedKnob);
    const unsigned mode = knobWords[0x6c / 4];
    const long double knobY = halfHeight + fields->originY;
    if ((mode & 1u) != 0) {
        const unsigned knobX = fields->originXWord;
        const float y = Narrow(knobY);
        PlaceCentre(placedKnob, knobX, Bits(y));
    } else {
        const float y = Narrow(knobY);
        long double x = fields->knobWidth;
        if ((mode & 2u) == 0) {
            x *= Half();
        }
        const float placedX = Narrow(x + fields->originX);
        PlaceCentre(placedKnob, Bits(placedX), Bits(y));
    }

    // These three native MOV captures must remain raw across the callback.
    const volatile unsigned capturedBarX = fields->barXWord;
    const volatile unsigned capturedBarWidth = fields->barWidthWord;
    const volatile unsigned capturedBarY = fields->barYWord;
    float width;
    float height;
    ElementExtent_515520(fields->control.node, &width, &height);

    const long double movedY =
        static_cast<long double>(Value(capturedBarY)) + fields->placementOffset;
    const unsigned movedControlTable = fields->control.table;
    const float y = Narrow(movedY);
    const long double left =
        static_cast<long double>(Value(capturedBarWidth)) * Half() +
        Value(capturedBarX);
    const float x = Narrow(left - static_cast<long double>(width) * Half());
    const auto* const moveTable =
        reinterpret_cast<const volatile SliderControl::Table*>(movedControlTable);
    moveTable->setOrigin(&control, Bits(x), Bits(y));
    fields->control.Dispatch().updateGeometry(&control);
    ElementExtent_515520(fields->firstEndCap, &width, &height);
    ElementExtent_515520(fields->secondEndCap, &width, &height);

    const long double firstHalfHeight = fields->knobHeight * Half();
    const unsigned firstX = fields->barXWord;
    void* const firstCap = fields->firstEndCap;
    const float firstY = Narrow(firstHalfHeight + fields->barY);
    PlaceCentre(firstCap, firstX, Bits(firstY));

    const long double secondHalfHeight = fields->knobHeight * Half();
    void* const secondCap = fields->secondEndCap;
    const float secondY = Narrow(secondHalfHeight + fields->barY);
    const float secondX = Narrow(
        static_cast<long double>(fields->barX) + fields->barWidth);
    PlaceCentre(secondCap, Bits(secondX), Bits(secondY));

    void* const optionalFrame = fields->frame;
    if (optionalFrame != nullptr) {
        const float frameY = Narrow(
            static_cast<long double>(fields->originY) - fields->insetY);
        const float frameX = Narrow(
            static_cast<long double>(fields->originX) - fields->insetX);
        using PlaceOrigin = void(void*, unsigned, unsigned);
        ::nfs::CodeAt<PlaceOrigin>(0x00524cc0u)(
            optionalFrame, Bits(frameX), Bits(frameY));
    }
}

}  // namespace nfs::frontend
