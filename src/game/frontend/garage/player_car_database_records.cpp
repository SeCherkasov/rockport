#include "game/frontend/garage/player_car_database_records.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "game/frontend/legacy/feplayercardb.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"

namespace nfs::math {
unsigned RandomBelow(unsigned);
}
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle*);
}

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f120(void*, unsigned char);
namespace {
constexpr unsigned kRecords = 200;
constexpr unsigned kWideRows = 75;
constexpr unsigned kCareerRows = 25;
constexpr unsigned kWideOffset = 0xfa0;
constexpr unsigned kCareerOffset = 0x8728;
constexpr unsigned kFree = 0xffffffffu;

template<class T> volatile T& Borrow(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
volatile PlayerCarRecord* Records(const FEPlayerCarDB* owner) {
    return reinterpret_cast<volatile PlayerCarRecord*>(
        const_cast<unsigned char*>(owner->pad_0));
}
PlayerCarWideRow* WideRow(FEPlayerCarDB* owner, unsigned index) {
    return reinterpret_cast<PlayerCarWideRow*>(owner->pad_0 + kWideOffset) + index;
}
PlayerCarCareerRow* CareerRow(const FEPlayerCarDB* owner, unsigned index) {
    return reinterpret_cast<PlayerCarCareerRow*>(
        const_cast<unsigned char*>(owner->pad_0) + kCareerOffset) + index;
}
volatile PlayerCarCareerRow* LiveCareerRow(const FEPlayerCarDB* owner,
                                          unsigned char index) {
    // Lookup accepts the extra row at index25, although creation scans25 rows.
    if (index <= kCareerRows) {
        auto* const row = static_cast<volatile PlayerCarCareerRow*>(CareerRow(owner, index));
        if (row->index != 0xff) return row;
    }
    return Opaque(static_cast<volatile PlayerCarCareerRow*>(nullptr));
}
// Incoming ECX remains the database at the following RecordAt call in Retire.
__attribute__((used, noinline)) void NFS_THISCALL FoldHistory(
        FEPlayerCarDB* owner, unsigned char index) {
    auto* const row = LiveCareerRow(owner, index);
    if (row == nullptr) return;
    const unsigned total = row->unk_10;
    auto& historyTotal = *reinterpret_cast<unsigned*>(&owner->field_8ca0);
    Borrow(historyTotal) = Borrow(historyTotal) + total;
    using Half __attribute__((may_alias)) = unsigned short;
    const unsigned from = reinterpret_cast<unsigned>(&row->unk_14);
    const unsigned into = reinterpret_cast<unsigned>(&owner->field_8ca4);
    for (unsigned word = 0; word < 18; ++word) {
        const unsigned short value =
            *reinterpret_cast<volatile Half*>(from + word * sizeof(Half));
        auto& destination =
            *reinterpret_cast<volatile Half*>(into + word * sizeof(Half));
        const unsigned short previous = destination;
        destination = static_cast<unsigned short>(previous + value);
    }
}

__attribute__((used, noinline)) int NFS_THISCALL CountIdleRows(
        const FEPlayerCarDB* owner) {
    auto* const records = Records(owner);
    int count = 0;
    for (unsigned index = 0; index < kRecords; ++index) {
        if (records[index].key == kFree) continue;
        const unsigned char career = records[index].careerIndex;
        if (career == 0xff) continue;
        // Other invalid/free indices retain the original unchecked state read.
        if (LiveCareerRow(owner, career)->state == 0) ++count;
    }
    return count;
}

PlayerCarWideRow* CustomizationRow(const FEPlayerCarDB* owner,
                                  volatile PlayerCarRecord* record) {
    if (record == nullptr) return nullptr;
    const unsigned char index = record->wideIndex;
    return FEPlayerCarDB::WideRowByIndex(owner, index);
}

__attribute__((used, noinline)) void* NFS_THISCALL FindCustomizationTail(
        const FEPlayerCarDB* owner, unsigned key) {
    auto* const record = static_cast<volatile PlayerCarRecord*>(
        FEPlayerCarDB::LookupRecord(owner, key));
    auto* const row = CustomizationRow(owner, record);
    if (row == nullptr) return nullptr;
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(row) + 0x118u);
}

struct __attribute__((may_alias)) PublishedCarFields {
    unsigned char unk_00[0x48];
    unsigned unk_48;
    unsigned unk_4c;
    unsigned unk_50;
    unsigned unk_54;
    unsigned unk_58;
};

// The low result is the destination row; EDX carries the once-read source
// through restoration of the entry's saved ESI before the provider call.
__attribute__((used, noinline)) unsigned long long NFS_THISCALL PublishMetadataBorrowed(
        FEPlayerCarDB* owner, const volatile unsigned* arguments) {
    const unsigned key = arguments[0];
    auto* const record = static_cast<volatile PlayerCarRecord*>(
        FEPlayerCarDB::LookupRecord(owner, key));
    auto* const source = reinterpret_cast<volatile PublishedCarFields*>(arguments[1]);
    const unsigned field48 = source->unk_48;
    record->unk_04 = field48;
    const unsigned field50 = source->unk_50;
    record->unk_08 = field50;
    const unsigned field58 = source->unk_58;
    record->mask = field58;
    auto* const row = CustomizationRow(owner, record);
    return (static_cast<unsigned long long>(reinterpret_cast<unsigned>(source)) << 32) |
           reinterpret_cast<unsigned>(row);
}

struct __attribute__((may_alias)) FrontendFlagsView {
    unsigned char unk_00[0x38];
    unsigned kind;
    unsigned char unk_3c[0x1c];
    unsigned char unk_58;
};

struct FlagRefresh {
    PlayerCarRecord* record;
    attrib::CollectionHandle vehicle;
    attrib::CollectionHandle frontend;
    volatile bool vehicleArmed;
};

void ReleaseFlagVehicle(void* payload) {
    auto& state = *static_cast<FlagRefresh*>(payload);
    if (state.vehicleArmed) {
        state.vehicleArmed = false;
        attrib::HandleRelease(&state.vehicle);
    }
}

void RefreshFlagCollections(void* payload) {
    auto& state = *static_cast<FlagRefresh*>(payload);
    auto* const record = static_cast<volatile PlayerCarRecord*>(state.record);
    using Bind = void* NFS_THISCALL(attrib::CollectionHandle*, unsigned, unsigned, void*);
    const unsigned vehicleKey = record->unk_08;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&state.vehicle, vehicleKey);
    // Native reads this key before arming the sole vehicle unwind credit.
    const volatile unsigned frontendKey = record->unk_04;
    state.vehicleArmed = true;
    CodeAt<Bind>(0x0051e1a0u)(&state.frontend, frontendKey, 0u, nullptr);
    auto* const layout = reinterpret_cast<volatile FrontendFlagsView*>(
        static_cast<volatile attrib::CollectionHandle&>(state.frontend).base);
    const unsigned kind = layout->kind;
    if (kind <= 3) record->mask = record->mask | (0x10000u << kind);
    if (layout->kind != 3 && layout->unk_58 != 0)
        record->mask = record->mask | 1u;
    else
        record->mask = record->mask | 0x20u;
    // Frontend has no native unwind credit, even during its normal release.
    attrib::HandleRelease(&state.frontend);
    state.vehicleArmed = false;
    attrib::HandleRelease(&state.vehicle);
}
}  // namespace

__attribute__((noinline)) PlayerCarWideRow* NFS_THISCALL FEPlayerCarDB::ClaimWideRow() {
    for (unsigned index = 0; index < kWideRows; ++index) {
        auto* const row = WideRow(this, index);
        if (Borrow(row->index) != 0xff) continue;
        FillWords(row->unk_000, kFree, 0x45);
        Borrow(row->unk_114) = 0xffff;
        for (unsigned word = 0; word < 8; ++word) Borrow(row->unk_118[word]) = 0;
        Borrow(row->unk_118[7]) = 0;  // Native repeats the store at +134.
        ZeroWordsBlock(row->unk_138, 0x15);
        Borrow(row->unk_18c) = 0;
        Borrow(row->unk_190) = 0;
        Borrow(row->index) = static_cast<unsigned char>(index);
        return row;
    }
    return nullptr;
}

__attribute__((noinline)) PlayerCarCareerRow* NFS_THISCALL FEPlayerCarDB::CreateCareerRecord() {
    for (unsigned index = 0; index < kCareerRows; ++index) {
        auto* const row = CareerRow(this, index);
        if (Borrow(row->index) != 0xff) continue;
        auto* const fields = static_cast<volatile PlayerCarCareerRow*>(row);
        fields->index = 0xff;
        fields->unk_03 = 0;
        fields->state = 0;
        fields->unk_05 = 0;
        fields->unk_06 = 0;
        fields->unk_08 = 0;
        fields->unk_07 = 0;
        fields->unk_02 = 3;
        // These runs are DWORD stores, distinct from the halfword format used
        // by history. Their first store precedes the header counters.
        using Word __attribute__((may_alias)) = unsigned;
        auto* const first = reinterpret_cast<volatile Word*>(row->unk_18);
        auto* const second = reinterpret_cast<volatile Word*>(row->unk_28);
        first[0] = 0;
        fields->unk_0c = 0;
        fields->unk_10 = 0;
        fields->unk_14 = 0;
        fields->unk_16 = 0;
        first[1] = 0;
        first[2] = 0;
        first[3] = 0;
        second[0] = 0;
        second[1] = 0;
        second[2] = 0;
        second[3] = 0;
        fields->index = static_cast<unsigned char>(index);
        return row;
    }
    return nullptr;
}

__attribute__((noinline)) unsigned NFS_THISCALL FEPlayerCarDB::SumForKey(unsigned key, unsigned char which) const {
    auto* const record = static_cast<volatile PlayerCarRecord*>(
        FEPlayerCarDB::LookupRecord(this, key));
    const unsigned char index = record->careerIndex;
    if (index > kCareerRows) return reinterpret_cast<unsigned>(record) & 0xffff0000u;
    auto* const row = static_cast<volatile PlayerCarCareerRow*>(CareerRow(this, index));
    if (row->index == 0xff || row == nullptr)
        return reinterpret_cast<unsigned>(row) & 0xffff0000u;  // Native clears AX only.
    auto* const run = which != 0 ? row->unk_18 : row->unk_28;
    unsigned total = run[6];
    total += run[7];
    total += run[5];
    total += run[4];
    total += run[3];
    total += run[2];
    total += run[1];
    total += run[0];
    return total;
}

__attribute__((naked, noinline)) void NFS_THISCALL FEPlayerCarDB::BackupSoldCarHistory(
        unsigned char) {
    asm volatile("pushl %%ecx\n\tpushl 8(%%esp)\n\tcall %c0\n\tpopl %%ecx\n\tret $4"
                 :: "i"(&FoldHistory) : "memory");
}

__attribute__((noinline)) int NFS_THISCALL FEPlayerCarDB::CountCareerCars() const {
    auto* const records = Records(this);
    int count = 0;
    for (unsigned index = 0; index < kRecords; ++index) {
        if (records[index].key == kFree) continue;
        const unsigned mask = records[index].mask;
        if ((mask & 0xf0000u) == 0 || (mask & 2) == 0) continue;
        // Native separately reads the low BYTE after testing the held DWORD.
        auto* const lowMask = reinterpret_cast<volatile unsigned char*>(&records[index].mask);
        if ((*lowMask & 0x40) == 0) ++count;
    }
    return count;
}

__attribute__((naked, noinline)) int NFS_THISCALL FEPlayerCarDB::CountIdleCareerRows() const {
    asm volatile("pushl %%ecx\n\tcall %c0\n\tpopl %%ecx\n\tret"
                 :: "i"(&CountIdleRows) : "memory");
}

int FEPlayerCarDB::CountCustomCars() const {
    return CountMatchingCars(CustomCarTag);
}

__attribute__((noinline)) int NFS_THISCALL FEPlayerCarDB::CountMatchingCars(unsigned mask) const {
    auto* const records = Records(this);
    int count = 0;
    for (unsigned index = 0; index < kRecords; ++index) {
        if (records[index].key == kFree) continue;
        const unsigned both = records[index].mask & mask;
        if ((both & 0xffff0000u) != 0 && (both & 0xffffu) != 0) ++count;
    }
    return count;
}

__attribute__((noinline)) bool NFS_THISCALL FEPlayerCarDB::Retire(unsigned key, unsigned mask, unsigned char fold) {
    auto* const record = static_cast<volatile PlayerCarRecord*>(
        FEPlayerCarDB::LookupRecord(this, key));
    if (record == nullptr || record->key == kFree || (record->mask & mask) == 0)
        return false;
    if (fold != 0) BackupSoldCarHistory(record->careerIndex);
    const unsigned char wide = record->wideIndex;
    record->key = kFree;
    if (wide != 0xff) {
        auto* const row = static_cast<volatile PlayerCarWideRow*>(
            FEPlayerCarDB::WideRowByIndex(this, wide));
        row->index = 0xff;
    }
    const unsigned char career = record->careerIndex;
    if (career != 0xff) {
        auto* const row = static_cast<volatile PlayerCarCareerRow*>(RecordAt_56f120(this, career));
        row->index = 0xff;
    }
    return true;
}

__attribute__((noinline)) PlayerCarRecord* NFS_THISCALL FEPlayerCarDB::PickMatchingRecord(
        unsigned mask) {
    if ((mask & 0xf0000u) == 0) return nullptr;
    for (unsigned tries = 0; tries < kRecords; ++tries) {
        const unsigned draw = math::RandomBelow(kRecords);
        auto* const record = static_cast<int>(draw) < static_cast<int>(kRecords) ?
            reinterpret_cast<volatile PlayerCarRecord*>(reinterpret_cast<unsigned>(this) +
                                                        draw * sizeof(PlayerCarRecord)) :
            Opaque(static_cast<volatile PlayerCarRecord*>(nullptr));
        const unsigned both = record->mask & mask;
        if ((both & 0xffff0000u) != 0 && (both & 0xffffu) != 0)
            return const_cast<PlayerCarRecord*>(record);
    }
    return nullptr;
}

__attribute__((naked, noinline)) void NFS_THISCALL FEPlayerCarDB::PublishRecord(
        unsigned, void*) {
    asm volatile("pushl %%esi\n\t"
                 "leal 8(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\t"
                 "popl %%esi\n\ttestl %%eax, %%eax\n\tjz 1f\n\t"
                 "movl %%eax, %%ecx\n\tpushl %%edx\n\tcall %c1\n\t"
                 "1: ret $8"
                 :: "i"(&PublishMetadataBorrowed),
                    "i"(&FECustomizationRecord::ResolveIdTable) : "memory");
}

__attribute__((naked, noinline)) bool NFS_THISCALL FEPlayerCarDB::ReadCustomization(
        unsigned, void*) {
    asm volatile("pushl %%esi\n\tleal 8(%%esp), %%esi\n\t"
                 "pushl (%%esi)\n\tcall %c0\n\ttestl %%eax, %%eax\n\tjz 1f\n\t"
                 "pushl %%eax\n\tpushl 4(%%esi)\n\tcall " NFS_ASM_CODE(6813696) "\n\t"
                 "addl $8, %%esp\n\ttestb %%al, %%al\n\tsetne %%al\n\t"
                 "popl %%esi\n\tret $8\n\t1: xorb %%al, %%al\n\tpopl %%esi\n\tret $8"
                 :: "i"(&FindCustomizationTail) : "memory");
}

__attribute__((naked, noinline)) void NFS_THISCALL FEPlayerCarDB::WriteCustomization(
        unsigned, void*) {
    asm volatile("pushl %%esi\n\tleal 8(%%esp), %%esi\n\t"
                 "pushl (%%esi)\n\tcall %c0\n\ttestl %%eax, %%eax\n\tjz 1f\n\t"
                 "pushl %%eax\n\tpushl 4(%%esi)\n\tcall " NFS_ASM_CODE(6761984) "\n\t"
                 "addl $8, %%esp\n\t1: popl %%esi\n\tret $8"
                 :: "i"(&FindCustomizationTail) : "memory");
}

__attribute__((noinline)) void NFS_THISCALL PlayerCarRecord::RefreshFlags() {
    auto* const record = static_cast<volatile PlayerCarRecord*>(this);
    record->wideIndex = 0xff;
    record->careerIndex = 0xff;
    const volatile bool free = record->key == kFree;
    record->mask = 0;
    if (free) return;
    FlagRefresh state;
    state.record = this;
    state.vehicleArmed = false;
    platform::RunWithRuntimeCleanup(RefreshFlagCollections, ReleaseFlagVehicle, &state);
}

// Free binding symbols must preserve ECX and the original argument words.
// Spell the member symbols directly: member pointers are not asm immediates.
#if defined(_WIN32)
#define NFS_RECORD_METHOD_PREFIX "_"
#else
#define NFS_RECORD_METHOD_PREFIX ""
#endif
__attribute__((naked, noinline)) PlayerCarWideRow* NFS_THISCALL ClaimWideRowEntry(FEPlayerCarDB*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB12ClaimWideRowEv");
}
__attribute__((naked, noinline)) PlayerCarCareerRow* NFS_THISCALL CreateCareerRecordEntry(FEPlayerCarDB*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB18CreateCareerRecordEv");
}
__attribute__((naked, noinline)) unsigned NFS_THISCALL SumForKeyEntry(
        const FEPlayerCarDB*, unsigned, unsigned char) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZNK3nfs8frontend13FEPlayerCarDB9SumForKeyEjh");
}
__attribute__((naked, noinline)) void NFS_THISCALL BackupSoldCarHistoryEntry(
        FEPlayerCarDB*, unsigned char) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB20BackupSoldCarHistoryEh");
}
__attribute__((naked, noinline)) int NFS_THISCALL CountCareerCarsEntry(const FEPlayerCarDB*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZNK3nfs8frontend13FEPlayerCarDB15CountCareerCarsEv");
}
__attribute__((naked, noinline)) int NFS_THISCALL CountIdleCareerRowsEntry(const FEPlayerCarDB*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZNK3nfs8frontend13FEPlayerCarDB19CountIdleCareerRowsEv");
}
__attribute__((naked, noinline)) int NFS_THISCALL CountMatchingCarsEntry(const FEPlayerCarDB*, unsigned) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZNK3nfs8frontend13FEPlayerCarDB17CountMatchingCarsEj");
}
__attribute__((naked, noinline)) bool NFS_THISCALL RetireEntry(
        FEPlayerCarDB*, unsigned, unsigned, unsigned char) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB6RetireEjjh");
}
__attribute__((naked, noinline)) PlayerCarRecord* NFS_THISCALL PickMatchingRecordEntry(
        FEPlayerCarDB*, unsigned) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB18PickMatchingRecordEj");
}
__attribute__((naked, noinline)) void NFS_THISCALL PublishRecordEntry(
        FEPlayerCarDB*, unsigned, void*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB13PublishRecordEjPv");
}
__attribute__((naked, noinline)) bool NFS_THISCALL ReadCustomizationEntry(
        FEPlayerCarDB*, unsigned, void*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB17ReadCustomizationEjPv");
}
__attribute__((naked, noinline)) void NFS_THISCALL WriteCustomizationEntry(
        FEPlayerCarDB*, unsigned, void*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend13FEPlayerCarDB18WriteCustomizationEjPv");
}
__attribute__((naked, noinline)) void NFS_THISCALL RefreshFlagsEntry(PlayerCarRecord*) {
    asm volatile("jmp " NFS_RECORD_METHOD_PREFIX "_ZN3nfs8frontend15PlayerCarRecord12RefreshFlagsEv");
}
#undef NFS_RECORD_METHOD_PREFIX
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00580cd0, nfs::frontend::ClaimWideRowEntry);
NFS_DIAGNOSTIC_CODE(0x00580cd0, nfs::frontend::ClaimWideRowEntry);
NFS_BIND_CODE(0x00580d60, nfs::frontend::CreateCareerRecordEntry);
NFS_DIAGNOSTIC_CODE(0x00580d60, nfs::frontend::CreateCareerRecordEntry);
NFS_BIND_CODE(0x00580ea0, nfs::frontend::SumForKeyEntry);
NFS_DIAGNOSTIC_CODE(0x00580ea0, nfs::frontend::SumForKeyEntry);
NFS_BIND_CODE(0x00580fd0, nfs::frontend::BackupSoldCarHistoryEntry);
NFS_DIAGNOSTIC_CODE(0x00580fd0, nfs::frontend::BackupSoldCarHistoryEntry);
NFS_BIND_CODE(0x005810e0, nfs::frontend::CountCareerCarsEntry);
NFS_DIAGNOSTIC_CODE(0x005810e0, nfs::frontend::CountCareerCarsEntry);
NFS_BIND_CODE(0x005811a0, nfs::frontend::CountIdleCareerRowsEntry);
NFS_DIAGNOSTIC_CODE(0x005811a0, nfs::frontend::CountIdleCareerRowsEntry);
NFS_BIND_CODE(0x005812c0, nfs::frontend::CountMatchingCarsEntry);
NFS_DIAGNOSTIC_CODE(0x005812c0, nfs::frontend::CountMatchingCarsEntry);
NFS_BIND_CODE(0x00581370, nfs::frontend::RetireEntry);
NFS_DIAGNOSTIC_CODE(0x00581370, nfs::frontend::RetireEntry);
NFS_BIND_CODE(0x00581400, nfs::frontend::PickMatchingRecordEntry);
NFS_DIAGNOSTIC_CODE(0x00581400, nfs::frontend::PickMatchingRecordEntry);
NFS_BIND_CODE(0x00581470, nfs::frontend::PublishRecordEntry);
NFS_DIAGNOSTIC_CODE(0x00581470, nfs::frontend::PublishRecordEntry);
NFS_BIND_CODE(0x005814e0, nfs::frontend::ReadCustomizationEntry);
NFS_DIAGNOSTIC_CODE(0x005814e0, nfs::frontend::ReadCustomizationEntry);
NFS_BIND_CODE(0x00581550, nfs::frontend::WriteCustomizationEntry);
NFS_DIAGNOSTIC_CODE(0x00581550, nfs::frontend::WriteCustomizationEntry);
NFS_BIND_CODE(0x005815b0, nfs::frontend::RefreshFlagsEntry);
NFS_DIAGNOSTIC_CODE(0x005815b0, nfs::frontend::RefreshFlagsEntry);
