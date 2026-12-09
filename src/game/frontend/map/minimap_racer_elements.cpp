#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/frontend/legacy/minimap.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race { unsigned NFS_THISCALL Pending_735620(void*); }
namespace nfs::frontend {
void MarkSubtree(void*);
void ClearSubtree(void*);
void PublishTurn_514e20(void*, float);
void NFS_THISCALL PlaceRadarBlip_5675d0(void*, const float*, const float*, void*, char);

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<Fn*>(At<Pointer>(table, offset));
}
using Active = unsigned char NFS_THISCALL(void*);
using Object = void* NFS_THISCALL(void*);
}

struct Minimap::RacerElements {
    unsigned bank;
    unsigned cursor;
    unsigned blip;
    unsigned placed;
    Word position[2];
    Word facing[2];
};

void Minimap::ChooseRacerElements(RacerElements& work) {
    void* const session = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    work.placed = 0;
    // Native tests only AL of the accepted session query.
    const unsigned bank = static_cast<unsigned char>(race::Pending_735620(session)) != 0 ? 7u : 3u;
    work.bank = ::nfs::sim::ObjectIndexStorage::Address() + bank * 0x60u;
    work.cursor = At<Word>(reinterpret_cast<void*>(work.bank), 4);
}

void Minimap::PlaceRacerElements(RacerElements& work) {
    const unsigned initialCount = At<Word>(reinterpret_cast<void*>(work.bank), 0xc);
    if (work.cursor == work.cursor + initialCount * 4u) return;
    work.blip = reinterpret_cast<unsigned>(this) + 0xf0u;
    for (;;) {
        void* const racer = At<Pointer>(reinterpret_cast<void*>(work.cursor), 0);
        if (Slot<Active>(racer, 0x88)(racer) != 0) {
            void* const freshRacer = At<Pointer>(reinterpret_cast<void*>(work.cursor), 0);
            void* const object = Slot<Object>(freshRacer, 4)(freshRacer);
            ::nfs::frontend::Minimap::ProjectVehicleVectors(reinterpret_cast<float*>(work.position),
                              reinterpret_cast<float*>(work.facing), object);
            void* const node = At<Pointer>(reinterpret_cast<void*>(work.blip), 0);
            PlaceRadarBlip_5675d0(this, reinterpret_cast<const float*>(work.position),
                                reinterpret_cast<const float*>(work.facing), node, 0);
            ++work.placed;
            work.blip += 4u;
        }
        // Native reads count before start at the callback-sensitive bottom.
        const unsigned count = At<Word>(reinterpret_cast<void*>(work.bank), 0xc);
        const unsigned start = At<Word>(reinterpret_cast<void*>(work.bank), 4);
        work.cursor += 4u;
        if (work.cursor == start + count * 4u) return;
    }
}

void Minimap::ClearUnusedRacerElements(RacerElements& work) {
    for (unsigned index = work.placed; index < 8u; ++index) {
        void* const node = At<Pointer>(this, 0xf0u + index * 4u);
        MarkSubtree(node);
    }
}

void __attribute__((noipa, force_align_arg_pointer)) Minimap::UpdateRacerElements() {
    RacerElements work; // Native vector output scratch is not initialized.
    ChooseRacerElements(work);
    PlaceRacerElements(work);
    ClearUnusedRacerElements(work);
}

void Minimap::UpdateItemElement(void* item, unsigned* direction) {
    if (At<unsigned char>(item, 0x18) != 0) {
        void* const node = At<Pointer>(item, 8);
        MarkSubtree(node);
        return;
    }
    void* const node = At<Pointer>(item, 8);
    ClearSubtree(node);
    void* const freshNode = At<Pointer>(item, 8);
    // The two raw direction words are published after ClearSubtree.
    At<Word>(direction, 0) = 0;
    At<Word>(direction, 4) = 0x3f800000u;
    const float* const point = reinterpret_cast<const float*>(
        static_cast<unsigned char*>(item) + 0xc);
    PlaceRadarBlip_5675d0(this, point, reinterpret_cast<const float*>(direction), freshNode, 0);
    void* const turnedNode = At<Pointer>(item, 8);
    PublishTurn_514e20(turnedNode, 0.0f);
}

void __attribute__((noipa, force_align_arg_pointer)) Minimap::UpdateItemElements() {
    void* const head = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x30u);
    void* item = At<Pointer>(this, 0x30);
    Word direction[2]; // Hidden nodes do not initialize the shared native scratch.
    while (item != head) {
        UpdateItemElement(item, direction);
        item = At<Pointer>(item, 0); // The callback may replace the next link.
    }
}

namespace minimap_element_entries {
void __attribute__((noipa, force_align_arg_pointer)) RacersBody(Minimap* self) {
    self->UpdateRacerElements();
}
void __attribute__((noipa, force_align_arg_pointer)) ItemsBody(Minimap* self) {
    self->UpdateItemElements();
}
#define ELEMENT_FRONT(name, body) \
void NFS_THISCALL __attribute__((naked, noipa)) name(Minimap*) { \
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
                 : : "i"(&body) : "memory"); \
}
ELEMENT_FRONT(Racers, RacersBody)
ELEMENT_FRONT(Items, ItemsBody)
#undef ELEMENT_FRONT
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0057a110, nfs::frontend::minimap_element_entries::Racers);
NFS_DIAGNOSTIC_CODE(0x0057a110, nfs::frontend::minimap_element_entries::Racers);
NFS_BIND_CODE(0x0057a280, nfs::frontend::minimap_element_entries::Items);
NFS_DIAGNOSTIC_CODE(0x0057a280, nfs::frontend::minimap_element_entries::Items);
