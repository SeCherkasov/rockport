#include "game/race/status/race_publication.h"
#include "game/sim/world.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void NFS_THISCALL Apply_6828d0(void* self, unsigned mask);
void NFS_THISCALL RebindOwners_672b90(void* self);
}  // namespace nfs::car



namespace nfs::render {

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

// 0x006829D0, 181 bytes. Message handler for id 0x34027: the payload is the
// 16-byte aligned block after the header ((msg + 0x17) & ~0xF). While the
// flag at 0x00925860 is set the block only rebinds its entries (0x00672B90,
// thiscall, bare `ret`). Otherwise byte +0x0E is set on first sight (the
// original's counting loop after it stores nothing), and when the sim exists
// (0x006E8D10) the block is applied (0x006828D0, `ret 0x4`) with a mask of 1
// for user mode 1 (0x006E8DF0), 4 when the manager at 0x0091E000 has +0x1960
// equal to 1, and 0x80000 or 0x40000 as the word at 0x00982B34 is set or
// not. Answers 1, or 0 for any other id. Cdecl, bare `ret`.
using Rebind6829d0Fn = void NFS_THISCALL(void* block);
using Apply6829d0Fn = void NFS_THISCALL(void* block, unsigned mask);

int Handle_6829d0(unsigned* message) {
    if (*message != 0x34027u) {
        return 0;
    }
    unsigned char* const block = reinterpret_cast<unsigned char*>(
        (reinterpret_cast<unsigned>(message) + 0x17u) & ~0xfu);
    if (NFS_OBJ(bss_00925860) != 0) {
        ::nfs::Named<Rebind6829d0Fn>(&::nfs::car::RebindOwners_672b90)(block);
        return 1;
    }
    if (At<unsigned char>(block, 0x0e) == 0) {
        At<unsigned char>(block, 0x0e) = 1;
    }
    if (::nfs::sim::SimulationWorld::Exists()) {
        unsigned mask = 0;
        if (::nfs::sim::SimulationWorld::UserMode() == 1) {
            mask = 1;
        }
        unsigned char* const manager = Global<unsigned char*>(::nfs::race::PublishedRaceStatus::Address());
        if (manager != nullptr && At<int>(manager, 0x1960) == 1) {
            mask |= 4;
        }
        mask |= NFS_OBJ(bss_00982B34) != 0 ? 0x80000u : 0x40000u;
        ::nfs::Named<Apply6829d0Fn>(&::nfs::car::Apply_6828d0)(block, mask);
    }
    return 1;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006829d0, nfs::render::Handle_6829d0);
NFS_DIAGNOSTIC_CODE(0x006829d0, nfs::render::Handle_6829d0);
