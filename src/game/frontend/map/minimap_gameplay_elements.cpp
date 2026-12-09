#include "game/sim/interface_index_storage.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/map/map_icon_categories.h"
#include "game/frontend/legacy/minimap.h"
#include "game/sim/world.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
int NFS_THISCALL GatherVisibleIcons_5e4940(void*, void**, void*);
bool GPS_IsEngaged();
void PublishTurn_514e20(void*, float);
void NFS_THISCALL PlaceRadarBlip_5675d0(void*, const float*, const float*, void*, char);
void MarkSubtree(void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<Fn*>(At<Pointer>(table, offset));
}
using Vehicle = void* NFS_THISCALL(void*);
}

struct Minimap::GameplayElements {
    unsigned counters[MapIconCategories::Count];
    void* found[200];
};

void __attribute__((noipa, force_align_arg_pointer)) Minimap::UpdateSecondaryPlayerElement() {
    if (sim::SimulationWorld::UserMode() != 1u) return;
    const unsigned count = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
    void* player = nullptr;
    if (count != 0) {
        void* const players = reinterpret_cast<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        void* const array = At<Pointer>(players, 0);
        player = At<Pointer>(array, (count - 1u) * 4u);
    }
    player = Opaque(player); // Preserve the original unchecked empty-list path.
    void* const vehicle = Slot<Vehicle>(player, 4)(player);
    Word position[2];
    Word facing[2];
    ProjectVehicleVectors(position, facing, vehicle);
    void* const node = At<Pointer>(this, 0x94);
    PlaceRadarBlip_5675d0(this, reinterpret_cast<const float*>(position),
                        reinterpret_cast<const float*>(facing), node, 0);
}

int Minimap::GatherGameplayElements(GameplayElements& work, void* const volatile& viewer) {
    void* const marker = At<Pointer>(this, 0x114);
    MarkSubtree(marker);
    void* cursor = work.counters;
    unsigned words = MapIconCategories::Count;
    asm volatile("rep stosl" : "+D"(cursor), "+c"(words) : "a"(0u) : "memory");
    return GatherVisibleIcons_5e4940(static_cast<void*>(::nfs::attrib::GameplayManager::Current()), work.found, viewer);
}

void Minimap::PlaceGameplayElements(GameplayElements& work, int count) {
    const auto* const categories = MapIconCategories::Rows();
    for (int index = 0; index < count; ++index) {
        void* const result = work.found[index];
        const unsigned kind = At<unsigned short>(result, 0);
        const unsigned wanted = categories[kind].visibilityMask;
        if (wanted == 0) continue;
        const unsigned taken = At<Word>(work.counters, kind * 4u);
        if (taken >= 8u) continue;
        void* const state = At<Pointer>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
        if ((At<Word>(state, 0x40) & wanted) == 0) continue;
        void* const slot = At<Pointer>(this, 0x118u + (kind * 8u + taken) * 4u);
        At<Word>(work.counters, kind * 4u) = taken + 1u;
        if (slot != nullptr) PlaceGameplayElement(slot, result);
    }
}

void Minimap::ClearUnusedGameplayElements(GameplayElements& work) {
    for (unsigned kind = 0; kind < MapIconCategories::Count; ++kind) {
        const unsigned taken = work.counters[kind];
        for (unsigned position = taken; position < 8u; ++position) {
            void* const slot = At<Pointer>(this, 0x118u + (kind * 8u + position) * 4u);
            if (slot != nullptr) MarkSubtree(slot);
        }
    }
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::UpdateGameplayElements(void* const volatile& viewer) {
    GameplayElements work;
    const int count = GatherGameplayElements(work, viewer);
    PlaceGameplayElements(work, count);
    ClearUnusedGameplayElements(work);
}

struct Minimap::GameplayElement {
    unsigned pairs[4];
    void* record;
    unsigned short kind;
};

void Minimap::PrepareGameplayElement(GameplayElement& work, void* record) {
    work.record = record;
    work.kind = At<Half>(record, 0);
    work.pairs[2] = At<Word>(record, 0x10);
    work.pairs[3] = At<Word>(record, 0x14);
    work.pairs[0] = 0x3f800000u;
    work.pairs[1] = 0;
}

void Minimap::GateGameplayElement(GameplayElement& work) {
    if (work.kind != 0xf && !GPS_IsEngaged()) {
        const unsigned short flags = At<Half>(work.record, 2);
        if ((flags & 0x80u) != 0) {
            At<Half>(work.record, 2) = static_cast<unsigned short>(flags & 0xff7fu);
        }
    }
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::PlaceGameplayElement(void* const volatile& actualObject, void* record) {
    GameplayElement work;
    PrepareGameplayElement(work, record);
    GateGameplayElement(work);
    const unsigned char bright = static_cast<unsigned char>(At<unsigned char>(record, 2) >> 7);
    // The original object word is consumed only after the gate callback.
    void* const object = actualObject;
    PlaceRadarBlip_5675d0(this, reinterpret_cast<const float*>(&work.pairs[2]),
                        reinterpret_cast<const float*>(&work.pairs[0]), object, bright);
    PublishTurn_514e20(object, 0.0f);
}

namespace minimap_gameplay_entries {
void __attribute__((noipa, force_align_arg_pointer)) ElementBody(
    Minimap* self, void* const volatile* packet) {
    void* const record = packet[1];
    self->PlaceGameplayElement(packet[0], record);
}
void NFS_THISCALL __attribute__((naked, noipa)) Element(Minimap*, void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&ElementBody) : "eax", "memory");
}

void __attribute__((noipa, force_align_arg_pointer)) SecondaryBody(Minimap* self) {
    self->UpdateSecondaryPlayerElement();
}
void __attribute__((noipa, force_align_arg_pointer)) IconsBody(
    Minimap* self, void* const volatile* viewer) {
    self->UpdateGameplayElements(*viewer);
}
void NFS_THISCALL __attribute__((naked, noipa)) Secondary(Minimap*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&SecondaryBody) : "memory");
}
void NFS_THISCALL __attribute__((naked, noipa)) Icons(Minimap*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&IconsBody) : "eax", "memory");
}
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00594ea0, nfs::frontend::minimap_gameplay_entries::Secondary);
NFS_DIAGNOSTIC_CODE(0x00594ea0, nfs::frontend::minimap_gameplay_entries::Secondary);
NFS_BIND_CODE(0x0057a300, nfs::frontend::minimap_gameplay_entries::Icons);
NFS_DIAGNOSTIC_CODE(0x0057a300, nfs::frontend::minimap_gameplay_entries::Icons);
NFS_BIND_CODE(0x0057a1f0, nfs::frontend::minimap_gameplay_entries::Element);
NFS_DIAGNOSTIC_CODE(0x0057a1f0, nfs::frontend::minimap_gameplay_entries::Element);
