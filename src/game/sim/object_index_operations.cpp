#include "game/sim/object_index_storage.h"
#include "game/sim/object_index_lifetime.h"

#include "core/hook.h"
#include "game/array/erase.h"
#include "game/array/wordvector.h"
#include "game/sim/interface_index.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {

// Only the busy predicate belongs to this borrowed object prefix.
struct __attribute__((may_alias)) BusyObject {
    struct __attribute__((may_alias)) Table {
        void* unknown00[23];
        using Ask = unsigned char NFS_THISCALL(BusyObject*);
        Ask* volatile ask;
    };
    Table* volatile table;
};
static_assert(offsetof(BusyObject::Table, ask) == 0x5cu);

bool ProbeBusyObject(unsigned word) {
    auto* const object = reinterpret_cast<BusyObject*>(word);
    return object->table->ask(object) != 0u;
}

unsigned ObjectWord(void* face) {
    const unsigned address = reinterpret_cast<unsigned>(face);
    return address != 0u ? address - 8u : 0u;
}

InterfaceIndex& SelectSlot(void* storage, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(storage) + index * 0x60u;
    return *reinterpret_cast<InterfaceIndex*>(address);
}

void EnsureAdmissionRoom(InterfaceIndex& slot) {
    const unsigned count = slot.count;
    const unsigned capacity = slot.capacity;
    if (count >= capacity) {
        InterfaceIndexPolicy* const policy = slot.policy;
        const unsigned wanted = policy->grow(&slot, count + 1u);
        array::WordVecReserve(
            reinterpret_cast<array::wordvecdetail::WordVec*>(&slot), wanted);
    }
}

unsigned PublishCapturedWord(InterfaceIndex& slot, unsigned value) {
    const unsigned count = slot.count;
    const unsigned data = reinterpret_cast<unsigned>(slot.words);
    const unsigned destination = data + count * 4u;
    if (destination != 0u) {
        *reinterpret_cast<volatile InterfaceIndexWord*>(destination) = value;
    }
    // The payload destination may alias this header's count cell.
    const unsigned updated = slot.count + 1u;
    slot.count = updated;
    return updated;
}

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile InterfaceIndexWord*>(address);
}

unsigned CompactSnapshot(InterfaceIndex& slot, const volatile unsigned& value) {
    const unsigned first = reinterpret_cast<unsigned>(slot.words);
    const unsigned count = slot.count;
    const unsigned end = first + count * 4u;
    unsigned out = first;
    if (out == end) return out;

    // Empty wrapped ranges never read the physical caller's key cell.
    const unsigned sought = value;
    while (ReadWord(out) != sought) {
        out += 4u;
        if (out == end) return out;
    }
    unsigned source = out + 4u;
    while (source != end) {
        const unsigned element = ReadWord(source);
        if (element != sought) {
            *reinterpret_cast<volatile InterfaceIndexWord*>(out) = element;
            out += 4u;
        }
        source += 4u;
    }
    return out;
}

// The bridge consumes only these three words, not another copy of the inputs.
struct RemovalTail {
    InterfaceIndex* slot;
    unsigned end;
    unsigned erase;
};
static_assert(sizeof(RemovalTail) == 12u);
static_assert(offsetof(RemovalTail, end) == 4u);
static_assert(offsetof(RemovalTail, erase) == 8u);

unsigned* PrepareRemovalTail(void* storage, volatile unsigned& value,
                             volatile unsigned& index, RemovalTail* tail) {
    const unsigned selected = index;
    InterfaceIndex& slot = SelectSlot(storage, selected);
    const unsigned out = CompactSnapshot(slot, value);
    // Native reloads both bounds even after an empty range or a failed search.
    const unsigned freshData = reinterpret_cast<unsigned>(slot.words);
    const unsigned freshCount = slot.count;
    const unsigned end = freshData + freshCount * 4u;
    tail->slot = &slot;
    tail->end = end;
    tail->erase = out != end;
    if (out != end) {
        // These are actual E+8/E+4 cells, in the native store order.
        index = end;
        value = out;
    }
    return reinterpret_cast<unsigned*>(out);
}
}  // namespace

unsigned NFS_THISCALL SimulationObjectIndexSlots::AdmitFace(void* face, unsigned index) {
    const unsigned captured = ObjectWord(face);
    InterfaceIndex& slot = SelectSlot(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address()), index);
    EnsureAdmissionRoom(slot);
    return PublishCapturedWord(slot, captured);
}

__attribute__((naked)) unsigned* NFS_THISCALL SimulationObjectIndexSlots::Remove(
    void*, unsigned, unsigned) {
    // E is entry ESP. Keep E+4/E+8 in place across the C++ stages and the tail.
    asm volatile("sub $12,%%esp\n\tmov %%esp,%%eax\n\tlea 16(%%esp),%%edx\n\t"
                 "push %%eax\n\tlea 4(%%edx),%%eax\n\tpush %%eax\n\t"
                 "push %%edx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 16(%%esp),%%esp\n\tmov (%%esp),%%ecx\n\t"
                 "mov 4(%%esp),%%edx\n\tcmpl $0,8(%%esp)\n\t"
                 "lea 12(%%esp),%%esp\n\tjne 1f\n\tret $8\n\t1: jmp %P1"
                 :: "i"(&PrepareRemovalTail), "i"(&array::EraseRange));
}

unsigned* NFS_THISCALL SimulationObjectIndexSlots::RemoveFace(void* face, unsigned index) {
    const unsigned value = ObjectWord(face);
    // Remove owns nested caller cells; the outer face-index cell stays intact.
    return Remove(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address()), value, index);
}

void* SimulationObjectIndexSlots::FirstObject(unsigned index) {
    const unsigned slot = ::nfs::sim::ObjectIndexStorage::Address() + index * 0x60u;
    // Add each field offset after low32 slot wrap, even for slot address zero.
    const unsigned count = ReadWord(slot + offsetof(InterfaceIndex, count));
    if (count == 0u) return nullptr;
    const unsigned data = ReadWord(slot + offsetof(InterfaceIndex, words));
    return reinterpret_cast<void*>(ReadWord(data));
}

bool SimulationObjectIndexSlots::AnyBusy() {
    const unsigned slot = ::nfs::sim::ObjectIndexStorage::Address() + 0x60u;
    const unsigned initialCount = ReadWord(slot + offsetof(InterfaceIndex, count));
    unsigned cursor = ReadWord(slot + offsetof(InterfaceIndex, words));
    if (cursor == cursor + initialCount * 4u) return false;
    do {
        const unsigned object = ReadWord(cursor);
        if (ProbeBusyObject(object)) return true;
        // Native keeps its cursor but reloads the live range after each false.
        const unsigned data = ReadWord(slot + offsetof(InterfaceIndex, words));
        const unsigned count = ReadWord(slot + offsetof(InterfaceIndex, count));
        cursor += 4u;
        if (cursor == data + count * 4u) return false;
    } while (true);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x0067ac20, nfs::sim::SimulationObjectIndexSlots::AdmitFace);
NFS_DIAGNOSTIC_CODE(0x0067ac20, nfs::sim::SimulationObjectIndexSlots::AdmitFace);
NFS_BIND_CODE(0x0067ad40, nfs::sim::SimulationObjectIndexSlots::Remove);
NFS_DIAGNOSTIC_CODE(0x0067ad40, nfs::sim::SimulationObjectIndexSlots::Remove);
NFS_BIND_CODE(0x0067dc70, nfs::sim::SimulationObjectIndexSlots::RemoveFace);
NFS_DIAGNOSTIC_CODE(0x0067dc70, nfs::sim::SimulationObjectIndexSlots::RemoveFace);
NFS_BIND_CODE(0x00425370, nfs::sim::SimulationObjectIndexSlots::FirstObject);
NFS_DIAGNOSTIC_CODE(0x00425370, nfs::sim::SimulationObjectIndexSlots::FirstObject);
NFS_BIND_CODE(0x006ef220, nfs::sim::SimulationObjectIndexSlots::AnyBusy);
NFS_DIAGNOSTIC_CODE(0x006ef220, nfs::sim::SimulationObjectIndexSlots::AnyBusy);
