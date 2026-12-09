#include "game/race/status/race_status.h"
#include "game/sim/bound_interface_registry.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/sim/registered_interface.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::race {
namespace {
template<class T> volatile T& Borrowed(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct __attribute__((may_alias)) OwnerPair { unsigned key; void* owner; };
struct __attribute__((may_alias)) InterfaceOwner { unsigned unk_00; void* interfaces; };
using Ready = unsigned char NFS_THISCALL(void*);

template<sim::RegisteredInterface::Kind Id, unsigned Slot>
bool HasUnreadyInterface(RaceStatus* status) {
    const int count = static_cast<volatile RaceStatus*>(status)->racerCount;
    unsigned racer = reinterpret_cast<unsigned>(status->racers);
    for (int i = 0; i < count; ++i, racer += sizeof(RacerInfo)) {
        const unsigned key = Borrowed<unsigned>(racer);
        if (key == 0) continue;
        // Native captures count before base and uses wrapped unsigned scale8.
        const unsigned size = ::nfs::sim::ReadBoundInterfaceCount();
        const unsigned base = ::nfs::sim::ReadBoundInterfaceDataWord();
        auto* const pair = static_cast<OwnerPair*>(stl::FindPairByKey_5d51f0(
            reinterpret_cast<void*>(base), reinterpret_cast<void*>(base + size * 8u), key));
        if (pair == nullptr) continue;
        void* const owner = static_cast<volatile OwnerPair*>(pair)->owner;
        if (owner == nullptr) continue;
        void* const list = static_cast<volatile InterfaceOwner*>(owner)->interfaces;
        void* const face = stl::SortedFindValue8(list, CodeAddress(static_cast<unsigned>(Id)));
        if (face == nullptr) continue;
        const unsigned table = Borrowed<unsigned>(reinterpret_cast<unsigned>(face));
        Ready* const ready = Borrowed<Ready*>(table + Slot);
        if (ready(face) == 0) return true;
    }
    return false;
}
static_assert(sizeof(OwnerPair) == 8);
static_assert(offsetof(OwnerPair, owner) == 4);
static_assert(offsetof(InterfaceOwner, interfaces) == 4);
}

bool NFS_THISCALL RaceStatus::HasUnreadyAudible(RaceStatus* status) {
    return HasUnreadyInterface<sim::RegisteredInterface::Kind::Audible, 4>(status);
}
bool NFS_THISCALL RaceStatus::HasUnreadyRenderable(RaceStatus* status) {
    return HasUnreadyInterface<sim::RegisteredInterface::Kind::Renderable, 8>(status);
}
}

namespace nfs::attrib {
bool NFS_THISCALL GameplayManager::AreStockCarsStopped(GameplayManager* manager) {
    using Moving = unsigned char NFS_THISCALL(void*);
    // The map sentinel is reread after each interface callback and cursor step.
    const unsigned address = reinterpret_cast<unsigned>(manager);
    auto& head = *reinterpret_cast<void* volatile*>(address + 0x90u);
    void* iterator = *static_cast<void* volatile*>(head);
    if (iterator == head) return true;
    do {
        void* const car = *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(iterator) + 0x10u);
        void* const list = *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(car) + 4u);
        void* const face = stl::SortedFindValue8(list, CodeAddress(0x004040e0));
        if (face != nullptr) {
            const unsigned table = *static_cast<volatile unsigned*>(face);
            auto* const moving = *reinterpret_cast<Moving* volatile*>(table + 0x5cu);
            if (moving(face) != 0) return false;
        }
        reinterpret_cast<containers::OrderedTreeCursor*>(&iterator)->Next(
            containers::OrderedTreeNilByte::Byte15);
    } while (iterator != head);
    return true;
}
}

NFS_BIND_CODE(0x005e95f0, nfs::race::RaceStatus::HasUnreadyAudible);
NFS_DIAGNOSTIC_CODE(0x005e95f0, nfs::race::RaceStatus::HasUnreadyAudible);
NFS_BIND_CODE(0x005e9660, nfs::race::RaceStatus::HasUnreadyRenderable);
NFS_DIAGNOSTIC_CODE(0x005e9660, nfs::race::RaceStatus::HasUnreadyRenderable);
NFS_BIND_CODE(0x005ebf30, nfs::attrib::GameplayManager::AreStockCarsStopped);
NFS_DIAGNOSTIC_CODE(0x005ebf30, nfs::attrib::GameplayManager::AreStockCarsStopped);
