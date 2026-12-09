#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/ai/original_data/low_rdata.h"
#include "game/ai/racing/race_potential_roster.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::message {
}  // namespace nfs::message

namespace nfs::stl {

void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);

}  // namespace nfs::stl

namespace nfs::array {


template <unsigned Counter, unsigned Container>
void* NFS_THISCALL RegisterId(void* self);

}  // namespace nfs::array

namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The one virtual slot shape this file needs over and over: a call through
// the object's own table, this in ecx.
inline void** VTable(void* object) {
    return *reinterpret_cast<void***>(object);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0042D110, 0x0042FFE0, 0x00432790: release a vector of 0x1C-byte elements
// back to the small-block pool and blank the three pointers.
//
// The byte count is ((cap - first) / 28) * 28 and not (cap - first): MSVC
// spelled it as the element count times the element size, and the division is
// the signed one with the 0x92492493 magic. FastMem::Free takes the free list
// from the size it is handed, so the size has to be the one the block was
// taken with.
void NFS_THISCALL FreeWideVector(void* self) {
    unsigned char* const first = At<unsigned char*>(self, 0x4);
    if (first != nullptr) {
        const int span = static_cast<int>(At<unsigned char*>(self, 0xc) - first);
        ::nfs::memory::PoolFree(first, static_cast<unsigned>(span / 28 * 28),
                                nullptr);
    }
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
}

// ---------------------------------------------------------------------------
// 0x0041D2B0, 0x0041D2F0, 0x004255A0: pick a descriptor out of the table at
// 0x0092CD18 -- stride 0x60, which the original writes as index * 3 shifted
// left by five -- and hand its array to a worker as a first/last pair. The
// element is four bytes wide: last is base + count * 4.
template <unsigned Worker>
void* RunOverTable(void* subject, unsigned index, void* first, void* second) {
    using WorkerFn = void(void*, void*, void*, void*, void*);
    // The table offset and end address use the original 32-bit arithmetic.
    const unsigned entryAddress =
        static_cast<unsigned>(::nfs::sim::ObjectIndexStorage::Address()) + (index * 3u) * 32u;
    void* const entry = reinterpret_cast<void*>(entryAddress);
    void* const base = At<void*>(entry, 0x4);
    const unsigned endAddress = reinterpret_cast<unsigned>(base) +
                                At<unsigned>(entry, 0xc) * 4u;
    if constexpr (Worker == 0x0040ed50u) {
        ::nfs::ai::RacePotentialRoster::MinimumNos(subject,
            static_cast<void**>(base), reinterpret_cast<void**>(endAddress),
            reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second));
    } else if constexpr (Worker == 0x0040edd0u) {
        // Native41D2F0 holds the output pointer in ESI across the fold. Keep
        // its identity independent of an incoming home that output may alias.
        void* const heldSubject = ::nfs::Opaque(subject);
        ::nfs::ai::RacePotentialRoster::MinimumInterfaceLimit(heldSubject,
            static_cast<void**>(base), reinterpret_cast<void**>(endAddress),
            reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second));
        return heldSubject;
    } else {
        ::nfs::CodeAt<WorkerFn>(Worker)(subject, base,
            reinterpret_cast<void*>(endAddress), first, second);
    }
    return subject;
}

namespace bounddetail {
struct Traits0042e340;
}  // namespace bounddetail

template <class T>
void* NFS_THISCALL ConstructBound(void* self, void* argument);

// Keep the accepted GameplayManager caller's template identity.
template <>
void* NFS_THISCALL ConstructBound<bounddetail::Traits0042e340>(void* self, void* registry) {
    return sim::VehicleCacheInterface::Initialize(self, registry);
}

// ---------------------------------------------------------------------------
// 0x004103F0 and 0x00410790: the same constructor without a subobject -- the
// object remembers itself in a global instead. The address it stores is
// self + 8 - 8, computed that way because the member runs on the subobject;
// the null test around it is MSVC's inlined construct() again and the pointer
// it tests can never be null.
template <unsigned Callback, auto Slot, auto Vtable>
void* NFS_THISCALL ConstructGlobal(void* self, void* argument) {
    At<unsigned>(self, 0x0) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x4) = argument;
    ::nfs::stl::SortedInsert8(argument, CodeAddress(Callback), self);

    unsigned char* const subobject = Bytes(self, 0x8);
    Global<unsigned char*>(Slot.Address()) =
        subobject != nullptr ? subobject - 8 : nullptr;
    At<unsigned>(self, 0x0) = Vtable.Address();
    return self;
}

// ---------------------------------------------------------------------------
// 0x0040A930 and 0x0040A970: scale one row of a table of three-float rows.
// stdcall -- three arguments and no this, and the callee takes them off.
template <auto Table>
void NFS_STDCALL ScaleTableRow(unsigned index, float scale, float* out) {
    const float* const row =
        reinterpret_cast<const float*>(::nfs::OpaqueAt(Table.Address())) + index * 3u;
    out[0] = scale * row[0];
    out[1] = scale * row[1];
    out[2] = scale * row[2];
}

// ---------------------------------------------------------------------------
// 0x00404EB0: drain an iterator kept in a field, one step at a
// time. The value each step yields goes into a stack slot and is dropped.
template <unsigned Field>
void NFS_THISCALL DrainIterator(void* self) {
    void* iterator = At<void*>(self, Field);
    if (static_cast<unsigned char>(reinterpret_cast<::nfs::message::ActionQueue*>(iterator)->IsEmpty()) != 0) {
        return;
    }
    for (;;) {
        void* value = nullptr;
        value = reinterpret_cast<::nfs::message::ActionQueue*>(At<void*>(self, Field))->GetAction();
        reinterpret_cast<::nfs::message::ActionQueue*>(At<void*>(self, Field))->Advance();
        iterator = At<void*>(self, Field);
        if (static_cast<unsigned char>(reinterpret_cast<::nfs::message::ActionQueue*>(iterator)->IsEmpty()) !=
            0) {
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// 0x00406F30: four fields have to be there, a virtual has to
// say no, and then the answer is whatever the fallback says, as a zero or a
// one. Any missing field is a plain no.
template <unsigned Fallback>
bool NFS_THISCALL ReadyAndIdle(void* self, unsigned) {
    using QueryFn = unsigned char NFS_THISCALL(void*);

    if (At<void*>(self, 0x48) == nullptr) {
        return false;
    }
    if (At<void*>(self, 0x54) == nullptr) {
        return false;
    }
    if (At<void*>(self, 0x58) == nullptr) {
        return false;
    }
    if (At<void*>(self, 0x4c) == nullptr) {
        return false;
    }
    void* const other = At<void*>(self, 0x54);
    if (reinterpret_cast<QueryFn*>(VTable(other)[25])(other) != 0) {
        return false;
    }
    return CodeAt<QueryFn>(Fallback)(self) != 0;
}

// ---------------------------------------------------------------------------
// 0x004045A0: two flags, one of them global.
int NFS_THISCALL BothFlags_4045a0(void* self) {
    if (At<unsigned char>(self, 0x51) == 0) {
        return 0;
    }
    if (Global<unsigned char>(NFS_AT(bss_009B3829)) == 0) {
        return 0;
    }
    return 1;
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x0042d110, nfs::sweep25::FreeWideVector);
NFS_DIAGNOSTIC_CODE(0x0042d110, nfs::sweep25::FreeWideVector);
NFS_BIND_CODE(0x0042ffe0, nfs::sweep25::FreeWideVector);
NFS_DIAGNOSTIC_CODE(0x0042ffe0, nfs::sweep25::FreeWideVector);
NFS_BIND_CODE(0x00432790, nfs::sweep25::FreeWideVector);
NFS_DIAGNOSTIC_CODE(0x00432790, nfs::sweep25::FreeWideVector);

NFS_BIND_CODE(0x0041d2b0, nfs::sweep25::RunOverTable<0x0040ed50u>);
NFS_DIAGNOSTIC_CODE(0x0041d2b0, nfs::sweep25::RunOverTable<0x0040ed50u>);
NFS_BIND_CODE(0x0041d2f0, nfs::sweep25::RunOverTable<0x0040edd0u>);
NFS_DIAGNOSTIC_CODE(0x0041d2f0, nfs::sweep25::RunOverTable<0x0040edd0u>);



NFS_BIND_CODE(0x004103f0,
            nfs::sweep25::ConstructGlobal<0x00403a00u, NFS_COPY_LOCATION(bss_0092C674), NFS_COPY_LOCATION(sharedBaseDispatchTables)>);
NFS_DIAGNOSTIC_CODE(0x004103f0,
            nfs::sweep25::ConstructGlobal<0x00403a00u, NFS_COPY_LOCATION(bss_0092C674), NFS_COPY_LOCATION(sharedBaseDispatchTables)>);
NFS_BIND_CODE(0x00410790,
            nfs::sweep25::ConstructGlobal<0x00404d80u, NFS_COPY_LOCATION(bss_0092C67C), NFS_COPY_LOCATION(sharedBaseDispatchTables, ::nfs::copy::kPolicePopulationListenerTableOffset)>);
NFS_DIAGNOSTIC_CODE(0x00410790,
            nfs::sweep25::ConstructGlobal<0x00404d80u, NFS_COPY_LOCATION(bss_0092C67C), NFS_COPY_LOCATION(sharedBaseDispatchTables, ::nfs::copy::kPolicePopulationListenerTableOffset)>);

NFS_BIND_CODE(0x0040a930, nfs::sweep25::ScaleTableRow<NFS_COPY_LOCATION(rdata_00890E28)>);
NFS_DIAGNOSTIC_CODE(0x0040a930, nfs::sweep25::ScaleTableRow<NFS_COPY_LOCATION(rdata_00890E28)>);
NFS_BIND_CODE(0x0040a970, nfs::sweep25::ScaleTableRow<NFS_COPY_LOCATION(ramGoalOffsetRows)>);
NFS_DIAGNOSTIC_CODE(0x0040a970, nfs::sweep25::ScaleTableRow<NFS_COPY_LOCATION(ramGoalOffsetRows)>);

NFS_BIND_CODE(0x00404eb0, nfs::sweep25::DrainIterator<0x9cu>);
NFS_DIAGNOSTIC_CODE(0x00404eb0, nfs::sweep25::DrainIterator<0x9cu>);


NFS_BIND_CODE(0x00406f30, nfs::sweep25::ReadyAndIdle<0x00406f10u>);
NFS_DIAGNOSTIC_CODE(0x00406f30, nfs::sweep25::ReadyAndIdle<0x00406f10u>);

NFS_BIND_CODE(0x004045a0, nfs::sweep25::BothFlags_4045a0);
NFS_DIAGNOSTIC_CODE(0x004045a0, nfs::sweep25::BothFlags_4045a0);
