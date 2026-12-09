#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// SeedState, zCamera.obj.

namespace nfs::math {
float NFS_STDCALL NearestTurn(float reference, float angle);
}  // namespace nfs::math

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// State 0 does nothing at all; state 1 only takes the argument. Anything else
// seeds the target block first, and only then does the state become 1.
template <unsigned Field>
void NFS_THISCALL SeedState(void* self, unsigned value) {
    const unsigned state = At<unsigned>(self, 0x80);
    if (state == 0u) {
        return;
    }
    if (state != 1u) {
        ::nfs::StoreWord(self, 0xcc, At<unsigned>(self, 0x9c));
        At<unsigned>(self, 0xd0) = At<unsigned>(self, 0xa0);
        ::nfs::StoreWord(self, 0xfc, 0u);
        At<unsigned>(self, 0x100) = 0x42340000u;

        // Both floats are loaded before either is stored, which is the shape
        // of a copy the compiler could not prove non-overlapping.
        const float b4 = At<float>(self, 0xb4);
        const float b8 = At<float>(self, 0xb8);
        At<unsigned>(self, 0xe0) = At<unsigned>(self, 0xb0);
        At<float>(self, 0xe4) = b4;
        At<float>(self, 0xe8) = b8;

        At<unsigned>(self, 0x110) = 0u;
        At<unsigned>(self, 0x114) = 0u;
        At<unsigned>(self, 0x118) = 0x3f400000u;

        At<float>(self, 0xfc) =
            ::nfs::math::NearestTurn(At<float>(self, 0xcc), At<float>(self, 0xfc));

        At<unsigned>(self, 0x134) = 0u;
        At<unsigned>(self, 0x138) = 0x3f0e147bu;
    }
    At<unsigned>(self, 0x80) = 1u;
    At<unsigned>(self, Field) = value;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00476e70, nfs::frontend::SeedState<0x124u>);
NFS_DIAGNOSTIC_CODE(0x00476e70, nfs::frontend::SeedState<0x124u>);
NFS_BIND_CODE(0x00476f30, nfs::frontend::SeedState<0x128u>);
NFS_DIAGNOSTIC_CODE(0x00476f30, nfs::frontend::SeedState<0x128u>);
NFS_BIND_CODE(0x00476ff0, nfs::frontend::SeedState<0x120u>);
NFS_DIAGNOSTIC_CODE(0x00476ff0, nfs::frontend::SeedState<0x120u>);
