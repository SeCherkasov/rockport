#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/race/characters/gameplay_character.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct __attribute__((may_alias)) AttachedInterface {
    unsigned vtable;
    void* interfaces;
};
struct __attribute__((may_alias)) PlacementSource {
    unsigned char unk_00[0x28];
    GameplayCharacter::Words first;
    GameplayCharacter::Words second;
};
static_assert(offsetof(AttachedInterface, interfaces) == 4);
static_assert(offsetof(PlacementSource, first) == 0x28);
static_assert(offsetof(PlacementSource, second) == 0x34);

template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[offset / 4u];
}

inline void CopyWords(volatile GameplayCharacter::Words& target,
                      const void* data) {
    typedef unsigned RawWord __attribute__((may_alias));
    auto* const source = static_cast<const volatile RawWord*>(data);
    target.word0 = source[0];
    target.word1 = source[1];
    target.word2 = source[2];
}
}

void GameplayCharacter::Unspawn() {
    if ((flags & 2u) != 0) {
        attrib::GameplayManager::Current()->RemovePendingCharacter(this);
        flags &= 0xfdu;
    }
    auto* const held = static_cast<AttachedInterface*>(attachedObject);
    if (held != nullptr) {
        void* found = nullptr;
        if ((flags & 1u) == 0) {
            found = stl::SortedFindValue8(held->interfaces, CodeAddress(0x00402830u));
        }
        // Interface lookup can replace the attached object; hand off the fresh one.
        VirtualMethod<void NFS_THISCALL(void*, void*)>(&interface, 8)(
            &interface, attachedObject);
        if (found != nullptr) {
            VirtualMethod<void NFS_THISCALL(void*)>(found, 8)(found);
        }
    }
    state = 1;
}

void GameplayCharacter::Retire() {
    switch (state) {
    case 2:
    case 3:
        Unspawn();
        return;
    case 4:
    case 5: {
        void* const owner = attachedObject;
        if (VirtualMethod<long double NFS_THISCALL(void*)>(owner, 0x60)(owner) >
            NFS_OBJ(sharedFloatZero)) {
            Unspawn();
        }
        state = 5;
        return;
    }
    default:
        return;
    }
}

void GameplayCharacter::PlaceAndRegister(const void* origin, const void* heading,
                                        void* source, float scale) {
    Unspawn();
    long double scaled;
    // Keep the multiply before the word copies and its single-precision store
    // after them, as 601329..601368 do under the current x87 control word.
    __asm__ volatile("flds %1\n\tfmuls %2" : "=t"(scaled)
        : "m"(scale), "m"(NFS_OBJ(sharedMetresPerSecondPerMilePerHour)) : "memory");
    CopyWords(unk_40, origin);
    CopyWords(unk_50, heading);
    __asm__ volatile("fstps %0" : "=m"(unk_5c) : "t"(scaled) : "st", "memory");
    auto* const placement = static_cast<PlacementSource*>(source);
    CopyWords(unk_60, &placement->first.word0);
    CopyWords(unk_70, &placement->second.word0);
    unk_4e = 0;
    AdvanceSpawn();
    attrib::GameplayManager::Current()->AddPendingCharacter(this);
    flags |= 2u;
}

}  // namespace nfs::race
