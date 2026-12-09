#include "game/audio/effects/sfx_object.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// PostSiren, zEAXSound2.obj.

namespace nfs::audio {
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
using Loop4cfd10AttributeFn = void* NFS_THISCALL(void* instance,
                                                 unsigned key,
                                                 unsigned index);
using Loop4cfd10DefaultFn = void*(unsigned size);

using Post4e8620Fn = void* NFS_THISCALL(void* self, unsigned first,
                                        unsigned second, unsigned third,
                                        unsigned fourth, unsigned fifth,
                                        unsigned sixth, unsigned seventh,
                                        unsigned char eighth);

// 0x004E8620, 105 bytes. Posts the siren sample: row 1 of the attribute
// 0x8ACA07F9 of the sound manager's instance [0x00911FA8]+0x94 for the
// modes 2 and 3 (+0x24), row 0 otherwise (default area 0x10 when missing),
// is handed by value with 6, 4, -1, 1 to 0x004E52C0, whose answer is
// passed back. Thiscall, bare `ret`.
void* NFS_THISCALL PostSiren_4e8620(void* self) {
    const int mode = At<int>(self, 0x24u);
    const unsigned row = (mode == 2 || mode == 3) ? 1u : 0u;
    void* record = ::nfs::CodeAt<Loop4cfd10AttributeFn>(0x00454810u)(
        At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x94u), 0x8aca07f9u, row);
    if (record == nullptr) {
        record = ::nfs::Named<Loop4cfd10DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x10u);
    }
    return ::nfs::Named<Post4e8620Fn>(&::nfs::audio::SFXObj::PostAsset)(
        self, At<unsigned>(record, 0x0u), At<unsigned>(record, 0x4u),
        At<unsigned>(record, 0x8u), At<unsigned>(record, 0xcu), 6u, 4u,
        0xffffffffu, 1);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e8620, nfs::audio::PostSiren_4e8620);
NFS_DIAGNOSTIC_CODE(0x004e8620, nfs::audio::PostSiren_4e8620);
