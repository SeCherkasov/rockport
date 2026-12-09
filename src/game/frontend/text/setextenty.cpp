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



// SetExtentY, zFe.obj.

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

// 0x00515450. The twin of the above over +0x3C and the word at +0x46.
void SetExtentY_515450(void* item, float amount) {
    if (item == nullptr) { return; }

    void* const record = At<void*>(item, 0x2c);
    const float previous = At<float>(record, 0x3c);

    long double value = static_cast<long double>(amount);
    const int kind = At<int>(item, 0x18);
    if (kind == 1 || kind == 7 || kind == 9 || kind == 12) {
        void* const measured =
            ::nfs::CodeAt<void*(void*, int, int)>(0x00503400u)(
                At<void*>(item, 0x24), 1, 0);
        value = static_cast<long double>(
                    static_cast<int>(At<short>(measured, 0x46))) *
                static_cast<long double>(amount);
        At<float>(record, 0x3c) = static_cast<float>(value);
    } else if (kind == 2 || kind == 5) {
        At<float>(record, 0x3c) = amount;
    }

    const long double window =
        static_cast<long double>(Global<float>(NFS_AT(sharedAudioAndMathFloat1eMinus6)));
    const long double before = static_cast<long double>(previous);
    if (value + window < before || value - window > before) {
        At<unsigned>(item, 0x1c) |= 0x400000u;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515450, nfs::frontend::SetExtentY_515450);
NFS_DIAGNOSTIC_CODE(0x00515450, nfs::frontend::SetExtentY_515450);
