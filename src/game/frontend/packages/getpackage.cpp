#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// GetPackage, zPhysics.obj.

namespace nfs::frontend {
namespace {// 0x00454810 Attrib::Instance::GetAttributePointer -- thiscall, `ret 0x8`.
using Attribute66af60Fn = const unsigned* NFS_THISCALL(void* self,
                                                       unsigned key,
                                                       unsigned index);
// 0x006269B0 Attrib::DefaultDataArea -- cdecl, one word.
using Default66af60Fn = const unsigned*(unsigned width);

}  // namespace

// 0x00672E00, 115 bytes. Physics::Upgrades::GetPackage: clear the eight
// words of the package, then for the seven kinds store the level and set
// the kind's bit in +0x1C when the mask attribute 0xCDC136E8 (4 default
// bytes) has it. cdecl, two words.
void GetPackage_672e00(void* instance, int* package) {
    package[0] = 0;
    package[1] = 0;
    package[2] = 0;
    package[3] = 0;
    package[4] = 0;
    package[5] = 0;
    package[6] = 0;
    package[7] = 0;
    package[7] = 0;
    for (int kind = 0; kind < 7; ++kind) {
        package[kind] =
            ::nfs::attrib::JunkmanSlotOperations::ReadLevel(instance, static_cast<unsigned>(kind));
        const unsigned* mask = ::nfs::CodeAt<Attribute66af60Fn>(0x00454810u)(
            instance, 0xCDC136E8u, 0u);
        if (mask == nullptr) {
            mask = ::nfs::CodeAt<Default66af60Fn>(0x006269b0u)(4u);
        }
        const unsigned bit = 1u << kind;
        if ((*mask & bit) != 0u) {
            package[7] |= static_cast<int>(bit);
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00672e00, nfs::frontend::GetPackage_672e00);
NFS_DIAGNOSTIC_CODE(0x00672e00, nfs::frontend::GetPackage_672e00);
