#include "game/sim/object_index_storage.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
bool Matches_514da0(const void*, const void*);
void MarkSubtree(void*);
void SelectEntryByKey(void*, const void*, char);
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
using Query = void* NFS_THISCALL(void*);
using Ask = unsigned char NFS_THISCALL(void*);
using Reach = long double NFS_THISCALL(void*);

unsigned CopArrayStart() {
    return At<Word>(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))), 0);
}
unsigned CopArrayCount() {
    return At<Word>(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u))), 0);
}
void* CopObject(unsigned cursor) {
    return At<Pointer>(reinterpret_cast<void*>(cursor), 0);
}
bool IsPairObject(unsigned cursor) {
    void* const object = CopObject(cursor);
    void* const kind = Slot<Query>(object, 0x44)(object);
    const unsigned value = At<Word>(kind, 0);
    return value == static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind());
}
bool WideCopView() {
    return At<unsigned char>(reinterpret_cast<void*>(NFS_AT(bss_0091CF00)), 0) != 0;
}
}

struct Minimap::CopElements {
    unsigned cursor;
    unsigned slot;
    unsigned count;
    bool pairPlaced;
    // Both native output pairs survive across iterations without initialization.
    Word position[2];
    Word facing[2];
};

bool Minimap::BeginCopElements(void* const volatile& sourceCell) {
    const unsigned tick = At<Word>(this, 0xc0);
    At<Word>(this, 0xc0) = tick + 1u;
    if (static_cast<int>(tick) >= 8) At<Word>(this, 0xc0) = 0;
    void* const source = sourceCell; // Native reads original S4 after both pulse stores.
    void* const holder = Slot<Query>(source, 0xac)(source);
    void* const subject = Slot<Query>(holder, 0xa0)(holder);
    if (WideCopView()) return true;
    return subject != nullptr && Slot<Ask>(subject, 0x2c)(subject) == 0;
}

void Minimap::SelectCopPair(void* entry, bool wide) {
    if (!wide && (entry == nullptr || Slot<Ask>(entry, 0x8c)(entry) == 0)) return;
    unsigned char near = 0;
    if (Slot<Query>(entry, 0x24)(entry) != nullptr) {
        // Native compares the virtual ST0 directly with F32, then tests AH41.
        // In particular, no F32/F80 spill is inserted before the comparison.
        asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tsetnp %[near]"
            : [near] "=qm"(near)
            : "t"(Slot<Reach>(entry, 0x74)(entry)),
              [limit] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_0089F248)))
            : "eax", "cc", "st", "memory");
    }
    if (near != 0) {
        const char* const name = reinterpret_cast<const char*>(NFS_AT(minimapTrackingElementName));
        const unsigned key = str::HashUpperUnsigned(name);
        void* const node = At<Pointer>(this, 0xcc);
        if (!Matches_514da0(node, reinterpret_cast<const void*>(key))) {
            const unsigned again = str::HashUpperUnsigned(name);
            void* const freshNode = At<Pointer>(this, 0xcc);
            SelectEntryByKey(freshNode, reinterpret_cast<const void*>(again), 1);
        }
    } else {
        const void* const key = reinterpret_cast<const void*>(0x001744b3u);
        void* const node = At<Pointer>(this, 0xcc);
        if (!Matches_514da0(node, key)) {
            void* const freshNode = At<Pointer>(this, 0xcc);
            SelectEntryByKey(freshNode, key, 1);
        }
    }
}

void Minimap::PlaceCopElement(CopElements& work, void* entry, bool pair, bool wide) {
    const float* const position = reinterpret_cast<const float*>(work.position);
    const float* const facing = reinterpret_cast<const float*>(work.facing);
    if (pair) {
        SelectCopPair(entry, wide);
        void* const first = At<Pointer>(this, 0xc8);
        PlaceRadarBlip_5675d0(this, position, facing, first, 0);
        void* const second = At<Pointer>(this, 0xcc);
        PlaceRadarBlip_5675d0(this, position, facing, second, 0);
        work.pairPlaced = true;
        return;
    }
    bool show = wide;
    if (!show && entry != nullptr && Slot<Ask>(entry, 0x8c)(entry) != 0) {
        show = At<unsigned char>(reinterpret_cast<void*>(NFS_AT(data_008F3AAC)), 0) != 0;
    }
    void* const node = At<Pointer>(reinterpret_cast<void*>(work.slot), 0);
    if (show) PlaceRadarBlip_5675d0(this, position, facing, node, 0);
    else MarkSubtree(node);
}

void Minimap::ColorCopElement(CopElements& work, void* entry) {
    if (IsPairObject(work.cursor)) return;
    volatile unsigned colour = 0xffccccccu;
    if (entry != nullptr && Slot<Ask>(entry, 0x14)(entry) != 0) {
        const int phase = At<int>(this, 0xc0);
        if (phase <= 2) colour = 0xff0000ffu;
        else if (phase >= 4 && phase <= 6) colour = 0xffa00000u;
    }
    const unsigned heldColour = colour;
    void* const node = At<Pointer>(reinterpret_cast<void*>(work.slot), 0);
    FEObject::PublishPackedColor(static_cast<FEObject*>(node), heldColour);
}

void Minimap::WalkCopElements(CopElements& work) {
    work.cursor = CopArrayStart();
    const unsigned initialCount = CopArrayCount();
    if (work.cursor == work.cursor + initialCount * 4u) return;
    work.slot = reinterpret_cast<unsigned>(this) + 0xd0u;
    for (;;) {
        void* const candidate = CopObject(work.cursor);
        if (Slot<Ask>(candidate, 0x88)(candidate) != 0) {
            if (work.count >= 8u) return;
            // Each virtual use reloads the array element after prior callbacks.
            void* const object = CopObject(work.cursor);
            void* const value = Slot<Query>(object, 4)(object);
            ::nfs::frontend::Minimap::ProjectVehicleVectors(reinterpret_cast<float*>(work.position),
                              reinterpret_cast<float*>(work.facing), value);
            void* const lookupObject = CopObject(work.cursor);
            void* const interfaces = At<Pointer>(lookupObject, 4);
            void* const entry = stl::SortedFindValue8(interfaces, CodeAddress(0x004038e0u));
            const bool pair = IsPairObject(work.cursor);
            const bool wide = WideCopView();
            PlaceCopElement(work, entry, pair, wide);
            ColorCopElement(work, entry);
            if (!IsPairObject(work.cursor)) {
                ++work.count;
                work.slot += 4u;
            }
        }
        const unsigned start = CopArrayStart();
        const unsigned count = CopArrayCount();
        work.cursor += 4u;
        if (work.cursor == start + count * 4u) return;
    }
}

void Minimap::ClearUnusedCopElements(CopElements& work) {
    if (work.count < 8u) {
        unsigned cursor = reinterpret_cast<unsigned>(this) + 0xd0u + work.count * 4u;
        unsigned left = 8u - work.count;
        do {
            void* const node = At<Pointer>(reinterpret_cast<void*>(cursor), 0);
            MarkSubtree(node);
            cursor += 4u;
        } while (--left != 0);
    }
    if (!work.pairPlaced) {
        void* const first = At<Pointer>(this, 0xc8);
        MarkSubtree(first);
        void* const second = At<Pointer>(this, 0xcc);
        MarkSubtree(second);
    }
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::UpdateCopElements(void* const volatile& source) {
    CopElements work;
    work.count = 0;
    work.pairPlaced = false;
    if (BeginCopElements(source)) WalkCopElements(work);
    ClearUnusedCopElements(work);
}

namespace minimap_cop_entries {
void __attribute__((noipa, force_align_arg_pointer)) Body(Minimap* self, void* const volatile* source) {
    self->UpdateCopElements(*source);
}
void NFS_THISCALL __attribute__((naked, noipa)) Update(Minimap*, void*) {
    // Preserve the late read of original S4 after the pulse stores.
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&Body) : "memory");
}
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00579e00, nfs::frontend::minimap_cop_entries::Update);
NFS_DIAGNOSTIC_CODE(0x00579e00, nfs::frontend::minimap_cop_entries::Update);
