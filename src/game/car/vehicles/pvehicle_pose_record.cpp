#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"

#include <cstring>

namespace nfs::car {
namespace {

using Query = void* NFS_THISCALL(void*);
using Word = unsigned NFS_THISCALL(void*);
using FetchVector = void NFS_THISCALL(void*, unsigned*);

template<class Function>
Function* Slot(void* face, unsigned offset) {
    const unsigned char* table;
    std::memcpy(&table, face, sizeof(table));
    Function* function;
    std::memcpy(&function, table + offset, sizeof(function));
    return function;
}

unsigned ReadWord(const void* source) {
    unsigned word;
    std::memcpy(&word, source, sizeof(word));
    return word;
}

void StoreWord(void* record, unsigned offset, unsigned word) {
    std::memcpy(static_cast<unsigned char*>(record) + offset, &word, sizeof(word));
}

void PublishVector(void* record, unsigned offset, const void* vector,
                   unsigned fourth) {
    auto* const source = static_cast<const unsigned char*>(vector);
    unsigned x = ReadWord(source);
    unsigned y = ReadWord(source + 4);
    unsigned z = ReadWord(source + 8);
    // Native captures the complete vector before any aliased record store.
    asm volatile("" : "+r"(x), "+r"(y), "+r"(z) : : "memory");
    StoreWord(record, offset, x);
    StoreWord(record, offset + 4, y);
    StoreWord(record, offset + 8, z);
    StoreWord(record, offset + 12, fourth);
}

}  // namespace

// 0x006704B0, 363 bytes, thiscall RET8; S4 is unread, S8 is the record.
// 0x0068913A installs 008AA81C at owner+B4. Its slot1 is 6704B0,
// also represented as slot4 of the copied 008AA810 table block.
// Thus receiver-88 is the owner's established +2C body interface.
// Both results define AL only; fields and vectors retain their raw DWORDs.
bool NFS_THISCALL PVehicle::CapturePoseRecord(void* self, void*, void* record) {
    auto* const base = static_cast<unsigned char*>(self) - 0xb4;
    auto* const vehicle = reinterpret_cast<PVehicle*>(base);
    if (vehicle->field_48 != 0) {
        return false;
    }

    unsigned ownerWord = ReadWord(&vehicle->field_34);
    asm volatile("" : "+r"(ownerWord) : : "memory");
    StoreWord(record, 0x48, ownerWord);

    void* const body = base + 0x2c;
    StoreWord(record, 0x50, Slot<Word>(body, 0x70)(body));
    void* const pose = Slot<Query>(body, 0x54)(body);
    if (pose != nullptr) {
        PublishVector(record, 0x00, Slot<Query>(pose, 0x20)(pose), 0u);

        unsigned scratch[3];
        Slot<FetchVector>(pose, 0x34)(pose, scratch);
        PublishVector(record, 0x10, scratch, 0u);

        PublishVector(record, 0x20, Slot<Query>(pose, 0x24)(pose), 0x3f800000u);
        PublishVector(record, 0x30, Slot<Query>(pose, 0x28)(pose), 0x3f800000u);
    }

    // This face is read after every pose call and record store: record may alias it.
    void* const tail = vehicle->field_108;
    if (tail != nullptr) {
        StoreWord(record, 0x54, Slot<Word>(tail, 0x0c)(tail));
    }
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006704b0, nfs::car::PVehicle::CapturePoseRecord);
NFS_DIAGNOSTIC_CODE(0x006704b0, nfs::car::PVehicle::CapturePoseRecord);
