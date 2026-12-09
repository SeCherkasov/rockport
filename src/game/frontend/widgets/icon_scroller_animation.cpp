#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/icon_scroller.h"

#include <bit>
#include "core/original.h"
#include "core/opaque.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void ElementOrigin_514fd0(void* element, float* x, float* y);

long double IconScroller::Load(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

void IconScroller::Store(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}

void IconScroller::StoreAndKeep(volatile float& destination, long double value) {
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}

void IconScroller::ClipItem(void* item, const volatile float& position) {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    const long double width = Load(fields->viewportWidth);
    const long double half = width * *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
    const long double lower = Load(fields->centre) - half;
    if (lower > Load(position)) {
        MarkSubtree(Item(item)->image);
    } else if (half + Load(fields->centre) < Load(position)) {
        MarkSubtree(Item(item)->image);
    } else {
        // Unordered comparisons take the 0x514cc0 branch.
        ClearSubtree(Item(item)->image);
    }
}

void IconScroller::BlendItemColor(void* item, const volatile float& mix) {
    BlendItemColorArgument(item, mix);
}

void IconScroller::BlendItemColorArgument(void*& argument, const volatile float& mix) {
    void* const item = static_cast<void* volatile&>(argument);
    if (item == nullptr) {
        return;
    }
    void* const sprite = Item(item)->image;
    if (sprite == nullptr || At<Word>(sprite, 0x2c) == 0) {
        return;
    }
    const unsigned to2 = At<unsigned char>(this, 0xf6);
    const unsigned to1 = At<unsigned char>(this, 0xf5);
    // Native S4 is scratch after the item and image have been held.
    auto& scratch = *reinterpret_cast<volatile Word*>(&argument);
    scratch = to2;
    const unsigned toWord = At<Word>(this, 0xf4);
    scratch = to1;
    scratch = toWord & 0xffu;
    const unsigned from2 = At<unsigned char>(this, 0xfa);
    scratch = from2;
    const unsigned from1 = At<unsigned char>(this, 0xf9);
    const unsigned fromWord = At<Word>(this, 0xf8);
    scratch = from1;
    scratch = fromWord & 0xffu;
    float inverse;
    Store(inverse, Load(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface))) - Load(mix));
    scratch = fromWord >> 24;
    scratch = toWord >> 24;
    const long double alphaSum = static_cast<long double>(fromWord >> 24) * Load(inverse) +
        static_cast<long double>(toWord >> 24) * Load(mix);
    const unsigned rawAlpha = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(alphaSum));
    const unsigned alpha = Item(item)->disabled != 0 ? 0x96u : rawAlpha & 0xffu;
    *reinterpret_cast<volatile unsigned char*>(&argument) = static_cast<unsigned char>(alpha);
    const long double greenSum = Load(inverse) * static_cast<long double>(from1) +
        static_cast<long double>(to1) * Load(mix);
    const unsigned green = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(greenSum)) & 0xffu;
    const long double blueSum = Load(inverse) * static_cast<long double>(fromWord & 0xffu) +
        static_cast<long double>(toWord & 0xffu) * Load(mix);
    const unsigned blue = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(blueSum)) & 0xffu;
    const long double redSum = Load(inverse) * static_cast<long double>(from2) +
        static_cast<long double>(to2) * Load(mix);
    const unsigned red = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(redSum)) & 0xffu;
    const unsigned freshAlpha = *reinterpret_cast<const volatile unsigned char*>(&argument);
    const unsigned packed = (freshAlpha << 24) | (red << 16) | (green << 8) | blue;
    ::nfs::frontend::FEObject::PublishPackedColor(
        reinterpret_cast<::nfs::frontend::FEObject*>(sprite),
        packed);
}

void IconScroller::AdvanceItem(void* item) {
    AdvanceItemArgument(item);
}

void IconScroller::AdvanceItemArgument(void*& argument) {
    void* const item = static_cast<void* volatile&>(argument);
    if (item == nullptr) {
        return;
    }
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Pair = void(void*, unsigned, unsigned);
    using Progress = long double NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);
    const long double offset = Load(fields->offset);
    const unsigned heightWord = Item(item)->heightWord;
    const long double start = Load(Item(item)->x);
    const unsigned widthWord = Item(item)->widthWord;
    void* const image = Item(item)->image;
    const long double centre = Load(fields->centre);
    float target;
    Store(target, (offset + start) + centre);
    CodeAt<Pair>(0x005155e0u)(image, widthWord, heightWord);
    const unsigned freshWidth = Item(item)->widthWord;
    const unsigned viewport = At<Word>(this, 0xcc);
    const unsigned anchor = At<Word>(this, 0xd4);
    Store(*reinterpret_cast<Float*>(&argument), CodeAt<Progress>(0x00573410u)(
        this, std::bit_cast<unsigned>(target), anchor, viewport, freshWidth));
    const bool below = Load(target) < Load(fields->centre);
    const long double remain = Load(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface))) -
        Load(*reinterpret_cast<volatile Float*>(&argument));
    const long double step = ((remain * remain) * remain) * Load(Item(item)->width);
    float position;
    Store(position, below ? step + Load(target) : Load(target) - step);
    ClipItem(item, position);
    const unsigned cross = At<Word>(this, 0xd8);
    void* const freshImage = Item(item)->image;
    CodeAt<Pair>(0x00525050u)(freshImage, std::bit_cast<unsigned>(position), cross);
    if (fields->expanding != 0 || fields->collapsing != 0) {
        const long double transition = Load(fields->transition);
        const long double duration = Load(At<Float>(this, 0xe8));
        Store(*reinterpret_cast<Float*>(&argument),
            (transition / duration) * Load(*reinterpret_cast<volatile Float*>(&argument)));
    }
    float blend = 0.0f;
    float first;
    float second;
    const unsigned mode = fields->resizeMode;
    if (mode == 0) {
        ElementOrigin_514fd0(Item(item)->image, &second, &first);
        blend = first;
    } else if (mode == 1 || mode == 2) {
        ElementOrigin_514fd0(Item(item)->image, &first, &blend);
        const long double progress = Load(*reinterpret_cast<volatile Float*>(&argument));
        const long double scaled = progress * Load(Item(item)->height);
        long double adjustment = Load(Item(item)->height) - scaled;
        if (mode == 1) {
            adjustment *= *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
        }
        Store(blend, adjustment + Load(blend));
    }
    const long double heightProgress = Load(*reinterpret_cast<volatile Float*>(&argument));
    void* const resizedImage = Item(item)->image;
    float height;
    Store(height, heightProgress * Load(Item(item)->height));
    float width;
    Store(width, Load(*reinterpret_cast<volatile Float*>(&argument)) * Load(Item(item)->width));
    CodeAt<Pair>(0x005155e0u)(resizedImage, std::bit_cast<unsigned>(width), std::bit_cast<unsigned>(height));
    void* const placedImage = Item(item)->image;
    ElementOrigin_514fd0(placedImage, &first, &second);
    CodeAt<Pair>(0x00524cc0u)(placedImage, std::bit_cast<unsigned>(first), std::bit_cast<unsigned>(blend));
    if (fields->blendColors != 0) {
        BlendItemColor(item, *reinterpret_cast<volatile Float*>(&argument));
    }
}

void IconScroller::Update() {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    if (fields->firstLink == ring || fields->selected == nullptr || fields->suspended != 0) {
        return;
    }
    if (fields->selectionDirty != 0) {
        const unsigned capacity = static_cast<unsigned>(fields->windowCount);
        const unsigned index = static_cast<unsigned>(fields->selectedIndex);
        const int reach = Signed(index - capacity);
        const unsigned count = static_cast<unsigned>(fields->itemCount);
        const int span = Signed(count - capacity - 1u);
        fields->selectionDirty = 0;
        reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x34u))
            ->Update(
                1, span, reach, reach);
        void* const current = fields->selected;
        float target;
        Store(target, -Load(Item(current)->x));
        using SetTarget = void NFS_THISCALL(void*, unsigned);
        CodeAt<SetTarget>(0x00467a30u)(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x90u),
            std::bit_cast<unsigned>(target));
        UpdateArrows();
    }
    void* item = Record(fields->firstLink);
    while (item != Record(ring)) {
        AdvanceItem(::nfs::Opaque(item));
        item = Record(Item(item)->next);
    }
    if (fields->expanding != 0) {
        const long double raised = Load(fields->transition) +
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
        StoreAndKeep(fields->transition, raised);
        if (raised >= Load(At<Float>(this, 0xe8))) {
            const unsigned limit = At<Word>(this, 0xe8);
            fields->expanding = 0;
            At<Word>(this, 0xe4) = limit;
        }
    } else if (fields->collapsing != 0) {
        const long double lowered = Load(fields->transition) -
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
        StoreAndKeep(fields->transition, lowered);
        if (lowered <= 0.0L) {
            At<Word>(this, 0xe4) = 0;
        }
    }
    using Advance = void(void*, unsigned, unsigned, unsigned);
    const unsigned elapsed = *reinterpret_cast<const volatile Word*>(NFS_AT(bss_009259BC));
    CodeAt<Advance>(0x006519e0u)(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x90u),
        elapsed, 0, 0);
}

void NFS_THISCALL IconScroller::ClipItemStorage(IconScroller* scroller, void* item, float position) {
    scroller->ClipItem(item, static_cast<const volatile float&>(position));
}

void NFS_THISCALL IconScroller::BlendItemColorStorage(IconScroller* scroller, void* item, float mix) {
    scroller->BlendItemColorArgument(item, static_cast<const volatile float&>(mix));
}

void NFS_THISCALL IconScroller::AdvanceItemStorage(IconScroller* scroller, void* item) {
    scroller->AdvanceItemArgument(item);
}

void NFS_THISCALL IconScroller::UpdateStorage(IconScroller* scroller) {
    scroller->Update();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005733b0, nfs::frontend::IconScroller::ClipItemStorage);
NFS_DIAGNOSTIC_CODE(0x005733b0, nfs::frontend::IconScroller::ClipItemStorage);
NFS_BIND_CODE(0x005734e0, nfs::frontend::IconScroller::BlendItemColorStorage);
NFS_DIAGNOSTIC_CODE(0x005734e0, nfs::frontend::IconScroller::BlendItemColorStorage);
NFS_BIND_CODE(0x00587b60, nfs::frontend::IconScroller::AdvanceItemStorage);
NFS_DIAGNOSTIC_CODE(0x00587b60, nfs::frontend::IconScroller::AdvanceItemStorage);
NFS_BIND_CODE(0x0059bb00, nfs::frontend::IconScroller::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0059bb00, nfs::frontend::IconScroller::UpdateStorage);
