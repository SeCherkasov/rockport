#include "game/car/vehicles/pvehicle.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using UnavailableQuery = unsigned NFS_THISCALL(void*);

// GetTunings returns the first of seven words through the movement vtable.
// Keep the published array and its one-time initialization flag together.
struct FallbackTuningStorage {
    unsigned words[7];
    unsigned flags;
    unsigned char unk_20[4];
};
static_assert(offsetof(FallbackTuningStorage, flags) == 0x1c);
static_assert(sizeof(FallbackTuningStorage) == 0x24);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit FallbackTuningStorage fallbackVehicleTuningStorage{};
#endif

FallbackTuningStorage& FallbackTunings() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return fallbackVehicleTuningStorage;
#else
    return *reinterpret_cast<FallbackTuningStorage*>(0x0092c6f4u);
#endif
}

volatile Word& Cell(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(object) + offset);
}
volatile Word& GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned char GlobalByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void* Record(PVehicle* vehicle) {
    return reinterpret_cast<void*>(Cell(vehicle, offsetof(PVehicle, tuningRecord)));
}
unsigned RecordIndex(void* record) {
    return Cell(record, offsetof(frontend::FECustomizationRecord, field_18c));
}
}  // namespace

unsigned* PVehicle::GetTunings() {
    void* const face = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0xac);
    void* const table = reinterpret_cast<void*>(Cell(face, 0));
    const auto query = reinterpret_cast<UnavailableQuery*>(Cell(table, 0x58));
    if (query(face) != 0) {
        return nullptr;
    }

    // Both the mode byte and record are read after the virtual query.
    if (GlobalByte(NFS_AT(bss_00926168)) == 0) {
        void* const record = Record(this);
        if (record == nullptr) {
            return nullptr;
        }
        const unsigned index = RecordIndex(record);
        return reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(record) +
                                           index * 0x1cu + 0x138u);
    }

    auto& fallback = FallbackTunings();
    volatile unsigned* const words = fallback.words;
    volatile unsigned& flags = fallback.flags;
    // 0x0067064d tests a byte, then separately reads and writes the word.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) == 0) {
        const unsigned oldFlags = flags;
        flags = oldFlags | 1u;
        for (unsigned i = 0; i < 7; ++i) {
            words[i] = 0;
        }
    }

    const unsigned carried = GlobalWord(NFS_AT(bss_00926164));
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
    words[0] = 0;
    words[4] = carried;
    words[5] = 0;
    words[6] = 0;
    return fallback.words;
}

void PVehicle::SetTuningsIncoming(PVehicle* self, const volatile unsigned& inputCell) {
    void* record = Record(self);
    if (record == nullptr) {
        return;
    }
    // Native captures S4 only after the first record null gate, then holds it.
    const auto* const values = reinterpret_cast<const volatile Word*>(inputCell);
    for (unsigned word = 0; word < 7; ++word) {
        if (word != 0) {
            record = Record(self);
        }
        const unsigned index = RecordIndex(record);
        const unsigned value = values[word];
        // Unsigned wrap also preserves native (index+12)*28 for word6.
        Cell(record, index * 0x1cu + 0x138u + word * 4u) = value;
    }
}

void PVehicle::SetTunings(const unsigned* values) {
    const volatile unsigned inputCell = reinterpret_cast<unsigned>(values);
    SetTuningsIncoming(this, inputCell);
}

unsigned* NFS_THISCALL PVehicle::GetTuningsEntry(void* face) {
    auto* const self = reinterpret_cast<PVehicle*>(reinterpret_cast<unsigned>(face) - 0xacu);
    return self->GetTunings();
}

void NFS_THISCALL PVehicle::SetTuningsEntry(void*, const unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\tsub $172,%%ecx\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%eax\n\tpush %%ecx\n\t"
        "call %c[target]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4\n\t"
        : : [target] "i"(&PVehicle::SetTuningsIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00670630, nfs::car::PVehicle::GetTuningsEntry);
NFS_DIAGNOSTIC_CODE(0x00670630, nfs::car::PVehicle::GetTuningsEntry);
NFS_BIND_CODE(0x006693d0, nfs::car::PVehicle::SetTuningsEntry);
NFS_DIAGNOSTIC_CODE(0x006693d0, nfs::car::PVehicle::SetTuningsEntry);

namespace nfs::car {

unsigned NFS_THISCALL ReadVehicleCollectionKey(void* storage) {
    return reinterpret_cast<attrib::CollectionHandle*>(static_cast<char*>(storage) + 0x24)->Key();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006880a0, nfs::car::ReadVehicleCollectionKey);
NFS_DIAGNOSTIC_CODE(0x006880a0, nfs::car::ReadVehicleCollectionKey);
