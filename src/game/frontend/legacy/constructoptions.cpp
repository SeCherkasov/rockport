#include "game/text/game_language.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Init_56d660(void* self);
void NFS_THISCALL ResetTuning_56d5e0(void* self);
}  // namespace nfs::frontend



// ConstructOptions, zFe2.obj.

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

// 0x005796A0. The constructor of the block of options: one scale of 1.0, a
// limit of 127.5, a handle of -1 and some forty flags that all start at one
// except the handful that start at zero.
//
// The byte at +0x17 is the only one that is not a constant -- it says whether
// the object behind 0x008F41C0 exists.
//
// The original writes the second half of the block through a pointer parked
// twenty bytes past +0x5C and reaches back and forth from it; the offsets
// here are the ones that pointer names.
void* NFS_THISCALL ConstructOptions_5796a0(void* self) {
    At<float>(self, 0x04) = 1.0f;
    At<unsigned char>(self, 0x10) = 0u;
    At<unsigned>(self, 0x08) = 0u;
    At<unsigned>(self, 0x0c) = 0u;
    At<unsigned char>(self, 0x14) = 1u;
    At<unsigned char>(self, 0x15) = 1u;
    At<unsigned char>(self, 0x16) = 1u;
    At<unsigned char>(self, 0x18) = 1u;
    At<unsigned char>(self, 0x19) = 0u;
    At<int>(self, 0x1c) = -1;
    At<unsigned char>(self, 0x20) = 1u;
    At<unsigned char>(self, 0x21) = 2u;
    At<unsigned char>(self, 0x22) = 0u;
    At<unsigned char>(self, 0x23) = 1u;
    At<float>(self, 0x24) = 127.5f;
    At<unsigned char>(self, 0x17) =
        reinterpret_cast<void*>(::nfs::text::GameLanguage::Current()) != nullptr ? 1u : 0u;

    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::ResetTuning_56d5e0)(
        static_cast<unsigned char*>(self) + 0x28);

    At<int>(self, 0x68) = 2;
    At<unsigned char>(self, 0x5c) = 1u;
    At<unsigned char>(self, 0x5d) = 1u;
    At<unsigned char>(self, 0x5e) = 1u;
    At<unsigned char>(self, 0x5f) = 1u;
    At<unsigned char>(self, 0x61) = 1u;
    At<unsigned char>(self, 0x62) = 1u;
    At<unsigned char>(self, 0x60) = 1u;
    At<unsigned char>(self, 0x63) = 1u;
    At<unsigned>(self, 0x64) = 0u;
    At<unsigned char>(self, 0x6c) = 0u;
    At<unsigned char>(self, 0x6d) = 0u;
    At<unsigned char>(self, 0x6e) = 1u;
    At<int>(self, 0x7c) = 2;
    At<unsigned char>(self, 0x70) = 1u;
    At<unsigned char>(self, 0x71) = 1u;
    At<unsigned char>(self, 0x72) = 1u;
    At<unsigned char>(self, 0x73) = 1u;
    At<unsigned char>(self, 0x75) = 1u;
    At<unsigned char>(self, 0x76) = 1u;
    At<unsigned char>(self, 0x74) = 1u;
    At<unsigned char>(self, 0x77) = 1u;
    At<unsigned>(self, 0x78) = 0u;
    At<unsigned char>(self, 0x80) = 0u;
    At<unsigned char>(self, 0x81) = 0u;
    At<unsigned char>(self, 0x82) = 1u;

    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::Init_56d660)(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005796a0, nfs::frontend::ConstructOptions_5796a0);
NFS_DIAGNOSTIC_CODE(0x005796a0, nfs::frontend::ConstructOptions_5796a0);
