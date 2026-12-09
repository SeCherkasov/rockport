#include "game/frontend/input/frontend_cursor.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widgets/fe_scroll_bar.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/input/controller.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);

namespace {
using Word __attribute__((may_alias)) = unsigned;

unsigned Raw(const float& value) {
    return *reinterpret_cast<const Word*>(&value);
}

float Narrow(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}

void ReadPointer(float* across, float* down) {
    ::nfs::frontend::FrontendCursor::ReadPosition(across, down);
}

bool PointerPressed(void* node) {
    using Hit = unsigned char(unsigned);
    return ::nfs::CodeAt<Hit>(0x0054e890u)(reinterpret_cast<unsigned>(node)) != 0;
}

bool PointerReleased(void* node) {
    using Hit = unsigned char(unsigned);
    return ::nfs::CodeAt<Hit>(0x0054e8e0u)(reinterpret_cast<unsigned>(node)) != 0;
}

void Place(void* node, unsigned across, unsigned down) {
    using SetOrigin = void(void*, unsigned, unsigned);
    ::nfs::CodeAt<SetOrigin>(0x00524cc0u)(node, across, down);
}
}  // namespace

void FEScrollBar::PollArrows() {
    volatile FEScrollBar* const fields = this;
    if (PointerReleased(fields->firstArrow)) {
        fields->pendingMove = -1;
        return;
    }
    if (PointerReleased(fields->secondArrow)) {
        fields->pendingMove = 1;
    }
}

void FEScrollBar::DragHandle() {
    volatile FEScrollBar* const fields = this;
    float pointerAcross;
    float pointerDown;
    ReadPointer(&pointerAcross, &pointerDown);
    const unsigned char selectedAxis = fields->axis;
    long double distance;
    if (selectedAxis != 0) {
        const long double pointer = pointerDown;
        void* const measuredHandle = fields->handle;
        const float base = Narrow(pointer - fields->pointerOffsetY);
        float across;
        float down;
        ElementExtent_515520(measuredHandle, &across, &down);
        const long double extent = fields->extentY;
        const long double origin = fields->originY;
        const float limit = Narrow(extent + origin - down);
        const long double lower = fields->originY;
        const long double chosen = base > lower ? base : lower;
        float clamped = limit;
        if (!(static_cast<long double>(limit) < chosen)) {
            clamped = Narrow(chosen);
        }
        void* const movedHandle = fields->handle;
        float originAcross;
        float originDown;
        ElementOrigin_514fd0(movedHandle, &originAcross, &originDown);
        Place(movedHandle, Raw(originAcross), Raw(clamped));
        distance = static_cast<long double>(pointerDown) -
                   fields->handlePositionY - fields->pointerOffsetY;
    } else {
        const long double pointer = pointerAcross;
        void* const measuredHandle = fields->handle;
        const float base = Narrow(pointer - fields->pointerOffsetX);
        float across;
        float down;
        ElementExtent_515520(measuredHandle, &across, &down);
        const long double extent = fields->extentX;
        const long double origin = fields->originX;
        const float limit = Narrow(extent + origin - across);
        const long double lower = fields->originX;
        const long double chosen = base > lower ? base : lower;
        float clamped = limit;
        if (!(static_cast<long double>(limit) < chosen)) {
            clamped = Narrow(chosen);
        }
        void* const movedHandle = fields->handle;
        float originAcross;
        float originDown;
        ElementOrigin_514fd0(movedHandle, &originAcross, &originDown);
        Place(movedHandle, Raw(clamped), Raw(originDown));
        distance = static_cast<long double>(pointerAcross) -
                   fields->handlePositionX - fields->pointerOffsetX;
    }

    if (!(distance > fields->step)) {
        const long double negativeStep = -static_cast<long double>(fields->step);
        if (!(distance < negativeStep)) {
            return;
        }
    }
    const long double quotient = distance / fields->step;
    fields->pendingMove = ::nfs::math::IntegerConversion::ToInt32(quotient);
}

void FEScrollBar::PageTowardPointer() {
    volatile FEScrollBar* const fields = this;
    float pointerAcross;
    float pointerDown;
    ReadPointer(&pointerAcross, &pointerDown);
    if (fields->axis != 0) {
        float across;
        float down;
        ElementOrigin_514fd0(fields->handle, &across, &down);
        if (pointerDown < down) {
            fields->pendingMove = -0x2710;
            return;
        }
        float secondAcross;
        float secondDown;
        ElementOrigin_514fd0(fields->handle, &secondAcross, &secondDown);
        const unsigned savedOrigin = Raw(secondDown);
        float extentAcross;
        float extentDown;
        ElementExtent_515520(fields->handle, &extentAcross, &extentDown);
        const long double edge = static_cast<long double>(extentDown) +
                                 __builtin_bit_cast(float, savedOrigin);
        if (edge < pointerDown) {
            fields->pendingMove = 0x2710;
        }
    } else {
        float across;
        float down;
        ElementOrigin_514fd0(fields->handle, &across, &down);
        if (pointerAcross < across) {
            fields->pendingMove = -0x2710;
            return;
        }
        float secondAcross;
        float secondDown;
        ElementOrigin_514fd0(fields->handle, &secondAcross, &secondDown);
        const unsigned savedOrigin = Raw(secondAcross);
        float extentAcross;
        float extentDown;
        ElementExtent_515520(fields->handle, &extentAcross, &extentDown);
        const long double edge = static_cast<long double>(extentAcross) +
                                 __builtin_bit_cast(float, savedOrigin);
        if (edge < pointerAcross) {
            fields->pendingMove = 0x2710;
        }
    }
}

void FEScrollBar::UpdatePointer() {
    volatile FEScrollBar* const fields = this;
    if (!input::controller::MousePointerEnabled()) {
        fields->pendingMove = 0x2711;
        fields->dragging = 0;
        return;
    }
    const unsigned char selectedStyle = fields->style;
    fields->pendingMove = 0x2711;
    if (selectedStyle == 0) {
        if (PointerPressed(fields->handle)) {
            fields->dragging = 1;
            ReadPointer(&pointerStartX, &pointerStartY);
            float across;
            float down;
            ElementOrigin_514fd0(fields->handle, &across, &down);
            const long double acrossDistance =
                static_cast<long double>(across) - fields->pointerStartX;
            void* const measuredHandle = fields->handle;
            fields->pointerOffsetX = Narrow(__builtin_fabsl(acrossDistance));
            float secondAcross;
            float secondDown;
            ElementOrigin_514fd0(measuredHandle, &secondAcross, &secondDown);
            const long double downDistance =
                static_cast<long double>(secondDown) - fields->pointerStartY;
            fields->pointerOffsetY = Narrow(__builtin_fabsl(downDistance));
        } else if (PointerPressed(fields->backing)) {
            PageTowardPointer();
        }
        const unsigned char released = input::CursorState::Published().buttons[0].released;
        if (released != 0) {
            fields->dragging = 0;
        }
    }
    if (fields->dragging != 0) {
        DragHandle();
        return;
    }
    PollArrows();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
void NFS_THISCALL FEScrollBar::PollArrowsStorage(FEScrollBar* bar) {
    bar->PollArrows();
}
void NFS_THISCALL FEScrollBar::DragHandleStorage(FEScrollBar* bar) {
    bar->DragHandle();
}
void NFS_THISCALL FEScrollBar::PageTowardPointerStorage(FEScrollBar* bar) {
    bar->PageTowardPointer();
}
void NFS_THISCALL FEScrollBar::UpdatePointerStorage(FEScrollBar* bar) {
    bar->UpdatePointer();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00575550, nfs::frontend::FEScrollBar::PollArrowsStorage);
NFS_DIAGNOSTIC_CODE(0x00575550, nfs::frontend::FEScrollBar::PollArrowsStorage);
NFS_BIND_CODE(0x00575590, nfs::frontend::FEScrollBar::DragHandleStorage);
NFS_DIAGNOSTIC_CODE(0x00575590, nfs::frontend::FEScrollBar::DragHandleStorage);
NFS_BIND_CODE(0x00575710, nfs::frontend::FEScrollBar::PageTowardPointerStorage);
NFS_DIAGNOSTIC_CODE(0x00575710, nfs::frontend::FEScrollBar::PageTowardPointerStorage);
NFS_BIND_CODE(0x00589900, nfs::frontend::FEScrollBar::UpdatePointerStorage);
NFS_DIAGNOSTIC_CODE(0x00589900, nfs::frontend::FEScrollBar::UpdatePointerStorage);
