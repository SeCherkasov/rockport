#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render



// SetExtentX, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}  // namespace

// 0x00515380 and 0x00515450, the same body twice over the two halves of the
// pair at +0x38 and +0x3C of the record at +0x2C. The pair is what 0x00524E20
// halves to pull a position back to the middle of the thing it draws, which is
// what says the two are extents rather than a position of their own.
//
// The kind at +0x18 picks one of three answers through the byte table at
// 0x00515440 (0,1,3,3,2,3,0,3,0,3,3,0 for kinds 1..12) and the four targets at
// 0x00515430. Kinds 1, 7, 9 and 12 take the extent as a multiplier of a word
// measured out of the object at +0x24; kinds 2 and 5 take it as it comes; every
// other kind, and every kind outside the table, leaves the field alone and only
// asks the question below.
//
// The question is whether the extent moved, and the answer raises bit 22 of the
// flags at +0x1C. The window is the 1e-06 at 0x00896ABC, and the two `fcomp`
// that decide it disagree about what to do when a comparison has no answer:
// the first sets the bit only on a strict "less", the second only on a strict
// "greater", so a NaN on either side leaves the bit alone. Both are written
// here as the plain `<` and `>` that behave the same way.
//
// The multiplied value is compared in the width the coprocessor keeps it, not
// in the width it is stored: the original uses `fst` rather than `fstp` and
// goes on holding the product. `long double` is what that is on this target.
void SetExtentX_515380(void* item, float amount) {
    if (item == nullptr) { return; }

    void* const record = At<void*>(item, 0x2c);
    const float previous = At<float>(record, 0x38);

    long double value = static_cast<long double>(amount);
    const int kind = At<int>(item, 0x18);
    if (kind == 1 || kind == 7 || kind == 9 || kind == 12) {
        void* const measured =
            ::nfs::CodeAt<void*(void*, int, int)>(0x00503400u)(
                At<void*>(item, 0x24), 1, 0);
        value = static_cast<long double>(
                    static_cast<int>(At<short>(measured, 0x44))) *
                static_cast<long double>(amount);
        At<float>(record, 0x38) = static_cast<float>(value);
    } else if (kind == 2 || kind == 5) {
        At<float>(record, 0x38) = amount;
    }

    const long double window =
        static_cast<long double>(Global<float>(NFS_AT(sharedAudioAndMathFloat1eMinus6)));
    const long double before = static_cast<long double>(previous);
    if (value + window < before || value - window > before) {
        At<unsigned>(item, 0x1c) |= 0x400000u;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515380, nfs::frontend::SetExtentX_515380);
NFS_DIAGNOSTIC_CODE(0x00515380, nfs::frontend::SetExtentX_515380);
