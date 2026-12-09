#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// AddIcon, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00585E90, 141 bytes. Adds an inline icon quad: the texture's extent
// (+0x44, +0x46) gives a quad from the given x, raised by half its height
// ([0x8933d4] times the height, negated and rounded), with full texture
// coordinates, depth 1.0, the colours and the trailing word (AddPoly,
// 0x582660, on the object). A made poly remembers the texture at +0xB0.
// The third word is not read, nor is ecx. Answers the width, reloaded
// from its float slot. Stdcall, six words, `ret 0x18`.
float NFS_THISCALL AddIcon_585e90(void* /*self*/, void* texture, float x, float unusedY,
                                 const unsigned* colours, void* object,
                                 void* trailing) {
    (void)unusedY;
    using AddPolyFn = void* NFS_THISCALL(void*, float, float, float, float,
                                         float, float, float, float, float,
                                         const unsigned*, void*);
    const int wide = At<short>(texture, 0x44);
    const int high = At<short>(texture, 0x46);
    volatile float slot;
    slot = static_cast<long double>(wide);
    const float width = slot;
    slot = -(NFS_OBJ(sharedGeneralHalf) * static_cast<long double>(high));
    const float top = slot;
    slot = top + static_cast<long double>(high);
    const float bottom = slot;
    slot = static_cast<long double>(width) + x;
    const float right = slot;
    void* const poly = ::nfs::CodeAt<AddPolyFn>(0x00582660u)(
        object, x, top, right, bottom, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
        colours, trailing);
    if (poly != nullptr) {
        At<void*>(poly, 0xb0) = texture;
    }
    return width;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00585e90, nfs::frontend::AddIcon_585e90);
NFS_DIAGNOSTIC_CODE(0x00585e90, nfs::frontend::AddIcon_585e90);
