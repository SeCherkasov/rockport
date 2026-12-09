#pragma once

#include "game/memory/runtime_memory.h"

#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL Accepts_7a4a40(void*, const void*);
void* NFS_THISCALL CopyInto_7a9e60(void*, const void*);
void* NFS_THISCALL ConstructEight_7a9ea0(void*, unsigned, unsigned, unsigned,
    unsigned, unsigned char, unsigned, unsigned, unsigned char);
unsigned NFS_THISCALL Value_7aef70(void*, void*);
}
namespace nfs::sweep13 {
void* NFS_THISCALL Lookup_7a4b80(void*, unsigned);
}

namespace nfs::frontend::customization_cart {
// Complete allocation observed at 7B5986; next/previous address link prefixes.
struct __attribute__((may_alias)) PendingPartCarrier {
    unsigned table;
    SelectablePartLink link;
    SelectablePartRecord* selected;
    SelectablePartRecord* saved;
    unsigned char marked;
    unsigned char unk_15[3];
};
static_assert(sizeof(PendingPartCarrier) == 0x18);
static_assert(offsetof(PendingPartCarrier, link) == 4);
static_assert(offsetof(PendingPartCarrier, selected) == 0xC);
static_assert(offsetof(PendingPartCarrier, saved) == 0x10);
static_assert(offsetof(PendingPartCarrier, marked) == 0x14);

template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline volatile CarCustomizeManager* View(CarCustomizeManager* owner) {
    return owner;
}
inline SelectablePartRecord* AllocateRecord() {
    return static_cast<SelectablePartRecord*>(::nfs::memory::runtime::Allocate(0x2C));
}
inline void DeleteCarrier(void* object) {
    using Delete = void NFS_THISCALL(void*, unsigned);
    void* const table = At<void*>(object, 0);
    At<Delete*>(table, 0)(object, 1);
}
} // namespace nfs::frontend::customization_cart
