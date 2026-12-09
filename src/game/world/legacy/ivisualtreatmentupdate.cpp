#include "game/render/lighting/xbox360_environment.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/render/ivisualtreatment.h"

// IVisualTreatment_UpdateVisualLook, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x0073E2F0. The record at +0x08 of one of two sub-objects copied into the
// working set. Which sub-object is chosen by the word at +0x00 -- one takes
// +0x1AC, two takes +0x184 and clears +0x17C as well -- and any other value
// takes neither, leaves the pointer at nothing and walks into it anyway. That
// is the original's own shape, not an omission here; the module is built with
// -fno-delete-null-pointer-checks precisely so that this stays a fault at the
// same address instead of becoming a trap the compiler invented.
//
// Two of the four scalars at the end go through the register stack and two
// through registers, and they are written that way: the pair the original
// loads with `fld` are floats and the pair it moves are words.
void NFS_THISCALL IVisualTreatment_UpdateVisualLook(void* self) {
    auto* const visual_treatment = static_cast<::nfs::attrib::IVisualTreatment*>(self);
    using BlockFn = void(void*, const void*);
    constexpr unsigned kCopyBlock = 0x00444fe0u;

    unsigned char* const base = static_cast<unsigned char*>(self);
    unsigned char* holder = nullptr;
    const int kind = visual_treatment->field_0;
    if (kind == 1) {
        holder = base + 0x1ac;
    } else if (kind == 2) {
        holder = base + 0x184;
        At<int>(self, 0x17c) = 0;
    }
    if (kind == 1 || kind == 2) {
        At<int>(self, 0x174) = 0;
        At<int>(self, 0x178) = 0;
    }

    unsigned char* const source =
        static_cast<unsigned char*>(At<void*>(holder, 0x08));
    const auto& handle = *reinterpret_cast<const attrib::CollectionHandle*>(holder);
    auto channel = [&handle, source](unsigned offset) {
        if (const float* profile =
                render::xbox360_environment::TryGetVisualLookOverrideAtOffset(handle, offset))
            return profile;
        return reinterpret_cast<const float*>(source + offset);
    };
    // This direct-copy path is used for fixed visual looks as well as the
    // interpolating 74bc20 path. Both must read the committed profile's values.
    ::nfs::CodeAt<BlockFn>(kCopyBlock)(base + 0x10, channel(0x40));
    const unsigned colourCurve = render::xbox360_environment::ActiveGraphicsProfile() ==
        GraphicsProfile::Xbox360 ? 0x40 : 0x80;
    ::nfs::CodeAt<BlockFn>(kCopyBlock)(base + 0x50, channel(colourCurve));
    ::nfs::CodeAt<BlockFn>(kCopyBlock)(base + 0xb0, channel(0));

    const float* const tint = channel(0xc0);
    __builtin_memcpy(&visual_treatment->field_a0, tint, sizeof(unsigned));
    visual_treatment->field_a4 = tint[1];
    visual_treatment->field_a8 = tint[2];
    __builtin_memcpy(&visual_treatment->field_ac, tint + 3, sizeof(unsigned));

    auto scalarWord = [&handle, holder](unsigned offset) {
        if (const float* profile =
                render::xbox360_environment::TryGetVisualLookOverrideAtOffset(handle, offset)) {
            unsigned word;
            __builtin_memcpy(&word, profile, sizeof(word));
            return word;
        }
        // Native reloads the live block for each of these four scalar words.
        return At<unsigned>(At<void*>(holder, 0x08), offset);
    };
    visual_treatment->field_90 = scalarWord(0xdc);
    visual_treatment->field_94 = scalarWord(0xd0);
    visual_treatment->field_98 = scalarWord(0xd4);
    visual_treatment->field_170 = scalarWord(0xd8);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073e2f0, nfs::world::IVisualTreatment_UpdateVisualLook);
NFS_DIAGNOSTIC_CODE(0x0073e2f0, nfs::world::IVisualTreatment_UpdateVisualLook);
