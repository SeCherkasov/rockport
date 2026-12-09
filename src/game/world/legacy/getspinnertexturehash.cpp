#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// GetSpinnerTextureHash, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00749310, 51 bytes. GetSpinnerTextureHash: the second word of the
// attribute named by the string at 0x008B4C1C (bStringHash 0x00460BF0,
// cdecl) of the car part at +0x150 (CarPart::GetAttribute 0x00739730,
// thiscall, `ret 0x8`, with 0); 0 without a part or an attribute. Cdecl,
// bare `ret`.
using Spinner749310HashFn = unsigned(const char* text);
using Spinner749310AttributeFn = void* NFS_THISCALL(void* part, unsigned key,
                                                    unsigned index);

unsigned GetSpinnerTextureHash_749310(void* car) {
    void* const part = At<void*>(car, 0x150);
    if (part == nullptr) {
        return 0;
    }
    const unsigned key = ::nfs::Named<Spinner749310HashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B4C1C)));
    void* const attribute =
        ::nfs::CodeAt<Spinner749310AttributeFn>(0x00739730u)(part, key, 0);
    if (attribute == nullptr) {
        return 0;
    }
    return At<unsigned>(attribute, 0x4);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00749310, nfs::world::GetSpinnerTextureHash_749310);
NFS_DIAGNOSTIC_CODE(0x00749310, nfs::world::GetSpinnerTextureHash_749310);
