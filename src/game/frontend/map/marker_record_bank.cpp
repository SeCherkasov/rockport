#include "game/frontend/map/marker_record_bank.h"
#include "core/hook.h"

namespace nfs::frontend {
constinit MarkerRecordBankStorage careerMarkerRecordStorage{};

volatile FEMarkerRecord& MarkerRecordBank::Primary(unsigned index) const {
    return *FEMarkerRecordAt(storage_, index);
}
volatile FEMarkerRecord& MarkerRecordBank::Secondary(unsigned index) const {
    return *FEMarkerSecondaryAt(storage_, index);
}
void MarkerRecordBank::InitializeStartup() {
    auto* const storage = &CareerMarkerRecords();
    MarkerRecordBank bank(storage);
    const auto clear = [](volatile FEMarkerRecord& record) {
        record.key_0 = 0;
        record.key_1 = 0;
        record.active = 0;
    };
    for (unsigned i = 0; i != 63u; ++i) clear(bank.Primary(i));
    for (unsigned i = 0; i != 6u; ++i) clear(bank.Secondary(i));
    static_cast<volatile MarkerRecordBankStorage*>(storage)->secondaryCount = 0;
}

MarkerRecordBank::ReadReply MarkerRecordBank::ReadSecondaryBorrowed(unsigned index,
        unsigned* const volatile& first, unsigned* const volatile& second) {
    const unsigned value = Secondary(index).key_0;
    *first = value;
    unsigned* const heldSecond = second;
    const unsigned last = Secondary(index).key_1;
    *heldSecond = last;
    return {index * 3u, last, reinterpret_cast<unsigned>(heldSecond)};
}
void MarkerRecordBank::ReadSecondary(unsigned index, unsigned* first, unsigned* second) {
    ReadSecondaryBorrowed(index, first, second);
}
unsigned MarkerRecordBank::InsertSecondary(unsigned first, unsigned second) {
    return InsertSecondaryBorrowed(first, second);
}
unsigned MarkerRecordBank::InsertSecondaryBorrowed(const volatile unsigned& first,
        const volatile unsigned& second) {
    for (unsigned slot = 0; slot != 6; ++slot) {
        if (Secondary(slot).key_0 != 0) continue;
        Secondary(slot).key_0 = first;
        Secondary(slot).key_1 = second;
        auto* const fields = static_cast<volatile MarkerRecordBankStorage*>(storage_);
        fields->secondaryCount = fields->secondaryCount + 1u;
        return slot * 3u;
    }
    return 6;
}
void* MarkerRecordBank::Clear(unsigned first, unsigned second) {
    for (unsigned slot = 0; slot != 0x3f; ++slot) {
        if (Primary(slot).key_0 != first || Primary(slot).key_1 != second ||
            Primary(slot).active != 1u) continue;
        Primary(slot).key_0 = 0;
        Primary(slot).active = 0;
        return FEMarkerRecordAt(storage_, slot);
    }
    return FEMarkerRecordBytes(storage_, 0x2fcu);
}
unsigned MarkerRecordBank::ContainsWord(unsigned first, unsigned second) const {
    unsigned slot = 0;
    for (; slot != 0x3f; ++slot) {
        if (Primary(slot).key_0 != first) continue;
        if (Primary(slot).key_1 != second && !(second == 0 && first == 0xe)) continue;
        if (Primary(slot).active == 1) break;
    }
    const unsigned cursor = reinterpret_cast<unsigned>(FEMarkerRecordAt(storage_, slot)) + 8u;
    return (cursor & 0xffffff00u) | (slot != 0x3f ? 1u : 0u);
}
bool MarkerRecordBank::Contains(unsigned first, unsigned second) const {
    return static_cast<unsigned char>(ContainsWord(first, second)) != 0;
}
void* MarkerRecordBank::ReleasePart(unsigned code) {
    unsigned slot;
    switch (code) {
        case 0x17u:
            slot = 8u;
            break;
        case 0x2cu:
            slot = 0xau;
            break;
        case 0x3eu:
            slot = 0xcu;
            break;
        case 0x3fu:
            slot = 9u;
            break;
        case 0x42u:
            slot = 0xbu;
            break;
        case 0x4cu:
            slot = 0x10u;
            break;
        case 0x4du:
            slot = 0xeu;
            break;
        case 0x53u:
        case 0x5bu:
        case 0x63u:
        case 0x64u:
        case 0x65u:
        case 0x66u:
        case 0x67u:
        case 0x68u:
        case 0x6bu:
        case 0x6cu:
        case 0x6du:
        case 0x6eu:
        case 0x6fu:
        case 0x70u:
        case 0x73u:
        case 0x7bu:
            slot = 0xfu;
            break;
        case 0x84u:
            slot = 0xdu;
            break;
        default:
            slot = 0u;
            break;
    }
    return Clear(slot, 0u);
}

void* MarkerRecordBank::ReleaseCategory(unsigned code) {
    unsigned slot;
    switch (code) {
        case 0u:
            slot = 6u;
            break;
        case 1u:
            slot = 1u;
            break;
        case 2u:
            slot = 5u;
            break;
        case 3u:
            slot = 7u;
            break;
        case 4u:
            slot = 2u;
            break;
        case 5u:
            slot = 4u;
            break;
        case 6u:
            slot = 3u;
            break;
        default:
            slot = 0u;
            break;
    }
    return Clear(slot, 0u);
}

namespace {
void* TransferPrimary(void* destination, const void* source) {
    unsigned count = 0xbd;
    asm volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(count) : : "memory");
    return destination;
}
}
void* MarkerRecordBank::CopyOut(void* destination) const {
    TransferPrimary(destination, storage_);
    return FEMarkerRecordBytes(destination, 0x2f4u);
}
void* MarkerRecordBank::CopyIn(void* source) {
    TransferPrimary(storage_, source);
    return static_cast<unsigned char*>(source) + 0x2f4;
}
}

NFS_BIND_CODE(0x008866b0, nfs::frontend::MarkerRecordBank::InitializeStartup);
NFS_DIAGNOSTIC_CODE(0x008866b0, nfs::frontend::MarkerRecordBank::InitializeStartup);
