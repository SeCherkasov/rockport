#include "game/frontend/legacy/feplayercardb.h"

#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/scalar_deleting_storage.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::sweep22 {
int NFS_THISCALL FEPlayerCarDB_ForAllCareerRecordsSum(void* self, void* visitor);
}

namespace nfs::frontend {
namespace {

struct CareerVisitor { unsigned table; };
struct CareerKindVisitor { unsigned table; unsigned char kind; };
static_assert(sizeof(CareerVisitor) == 4);
static_assert(sizeof(CareerKindVisitor) == 8);
static_assert(offsetof(CareerKindVisitor, kind) == 4);

// Preserve the full incoming register reply on these original base-dispatch
// entries. Each derived vtable keeps its own destructor identity.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreCareerVisitorDispatch(CareerVisitor*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_008A02A0, 0x1e0)),
                   [dispatch] "i"(offsetof(CareerVisitor, table))
                 : "memory");
}


__attribute__((naked, noipa))
CareerVisitor* NFS_THISCALL DeleteCareerVisitorBase(CareerVisitor*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A02A0, 0x1e0), &memory::runtime::ReleaseUnspecified);
}

// The 8A0750 visitor counts each row that the database traversal admits.
int NFS_THISCALL CountCareerRecord(CareerVisitor*, const void*) {
    return 1;
}

enum class StoredCounter { None, Bounty, Unknown8CA4, Unknown8CA6 };

template<class Visitor>
struct CareerTotal {
    FEPlayerCarDB* database;
    Visitor visitor;
    StoredCounter counter;
    int result;
    volatile bool armed;

    static void Accumulate(void* payload) {
        auto& total = *static_cast<CareerTotal*>(payload);
        const int career = sweep22::FEPlayerCarDB_ForAllCareerRecordsSum(
            total.database, &total.visitor);
        unsigned bits = __builtin_bit_cast(unsigned, career);
        // Native counters are loaded only after the visitor has returned.
        auto* const database = static_cast<volatile FEPlayerCarDB*>(total.database);
        switch (total.counter) {
        case StoredCounter::Bounty: {
            const int stored = database->field_8ca0;
            bits += __builtin_bit_cast(unsigned, stored);
            break;
        }
        case StoredCounter::Unknown8CA4: bits += database->field_8ca4; break;
        case StoredCounter::Unknown8CA6: bits += database->field_8ca6; break;
        case StoredCounter::None: break;
        }
        total.result = __builtin_bit_cast(int, bits); // Defined DWORD wrap.
        total.armed = false; // Normal native return never resets the visitor.
    }
    static void ResetUnwoundVisitor(void* payload) {
        auto& total = *static_cast<CareerTotal*>(payload);
        if (!total.armed) return;
        total.armed = false; // Disarm the sole own unwind credit before its store.
        static_cast<volatile Visitor*>(&total.visitor)->table =
            NFS_AT(rdata_008A02A0, 0x1e0); // Native base visitor table8A0480.
    }
    int Run() {
        armed = true; // Visitor table/kind are complete before native state0.
        platform::RunWithRuntimeCleanup(Accumulate, ResetUnwoundVisitor, this);
        return result;
    }
};

int SumCareer(FEPlayerCarDB* database, unsigned visitorTable, StoredCounter counter) {
    CareerTotal<CareerVisitor> total;
    total.database = database;
    total.visitor.table = visitorTable;
    total.counter = counter;
    return total.Run();
}
} // namespace

int NFS_THISCALL FEPlayerCarDB::TotalBounty(FEPlayerCarDB* self) {
    return SumCareer(self, NFS_AT(rdata_008A071C, 0xc), StoredCounter::Bounty);
}
int NFS_THISCALL FEPlayerCarDB::SumCareerCounter8CA4(FEPlayerCarDB* self) {
    return SumCareer(self, NFS_AT(rdata_008A071C, 0x14), StoredCounter::Unknown8CA4);
}
int NFS_THISCALL FEPlayerCarDB::SumCareerCounter8CA6(FEPlayerCarDB* self) {
    return SumCareer(self, NFS_AT(rdata_008A071C, 0x1c), StoredCounter::Unknown8CA6);
}
int NFS_THISCALL FEPlayerCarDB::SumCareerRecords(FEPlayerCarDB* self) {
    return SumCareer(self, NFS_AT(rdata_008A071C, 0x24), StoredCounter::None);
}
int NFS_THISCALL FEPlayerCarDB::SumCareerRecordsByKind(
        FEPlayerCarDB* self, unsigned char kind) {
    CareerTotal<CareerKindVisitor> total;
    total.database = self;
    total.visitor.table = NFS_AT(rdata_008A071C, 0x2c);
    total.visitor.kind = kind; // Only the low byte of this word is initialized.
    total.counter = StoredCounter::None;
    return total.Run();
}
int NFS_THISCALL FEPlayerCarDB::SumCareerRecords8A0750(FEPlayerCarDB* self) {
    return SumCareer(self, NFS_AT(rdata_008A071C, 0x34), StoredCounter::None);
}
} // namespace nfs::frontend

#define CAREER_TOTAL_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::FEPlayerCarDB::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::FEPlayerCarDB::name)
CAREER_TOTAL_ENTRY(0x00590500, TotalBounty);
CAREER_TOTAL_ENTRY(0x00590550, SumCareerCounter8CA4);
CAREER_TOTAL_ENTRY(0x005905a0, SumCareerCounter8CA6);
CAREER_TOTAL_ENTRY(0x005905f0, SumCareerRecords);
CAREER_TOTAL_ENTRY(0x00590630, SumCareerRecordsByKind);
CAREER_TOTAL_ENTRY(0x005906b0, SumCareerRecords8A0750);
#undef CAREER_TOTAL_ENTRY
NFS_BIND_CODE(0x00565c90, nfs::frontend::DeleteCareerVisitorBase);
NFS_DIAGNOSTIC_CODE(0x00565c90, nfs::frontend::DeleteCareerVisitorBase);

NFS_BIND_CODE(0x0056ed90, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed90>);
NFS_DIAGNOSTIC_CODE(0x0056ed90, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed90>);
NFS_BIND_CODE(0x0056eda0, nfs::memory::DeleteOwnedStorage<0x0056eda0, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed90>>);
NFS_DIAGNOSTIC_CODE(0x0056eda0, nfs::memory::DeleteOwnedStorage<0x0056eda0, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed90>>);
NFS_BIND_CODE(0x0056ede0, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ede0>);
NFS_DIAGNOSTIC_CODE(0x0056ede0, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ede0>);
NFS_BIND_CODE(0x0056edf0, nfs::memory::DeleteOwnedStorage<0x0056edf0, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ede0>>);
NFS_DIAGNOSTIC_CODE(0x0056edf0, nfs::memory::DeleteOwnedStorage<0x0056edf0, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ede0>>);
NFS_BIND_CODE(0x0056ee30, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee30>);
NFS_DIAGNOSTIC_CODE(0x0056ee30, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee30>);
NFS_BIND_CODE(0x0056ee40, nfs::memory::DeleteOwnedStorage<0x0056ee40, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee30>>);
NFS_DIAGNOSTIC_CODE(0x0056ee40, nfs::memory::DeleteOwnedStorage<0x0056ee40, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee30>>);
NFS_BIND_CODE(0x0056ee80, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee80>);
NFS_DIAGNOSTIC_CODE(0x0056ee80, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee80>);
NFS_BIND_CODE(0x0056ee90, nfs::memory::DeleteOwnedStorage<0x0056ee90, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee80>>);
NFS_DIAGNOSTIC_CODE(0x0056ee90, nfs::memory::DeleteOwnedStorage<0x0056ee90, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ee80>>);
NFS_BIND_CODE(0x0056eee0, nfs::frontend::RestoreCareerVisitorDispatch<0x0056eee0>);
NFS_DIAGNOSTIC_CODE(0x0056eee0, nfs::frontend::RestoreCareerVisitorDispatch<0x0056eee0>);
NFS_BIND_CODE(0x0056eef0, nfs::memory::DeleteOwnedStorage<0x0056eef0, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056eee0>>);
NFS_DIAGNOSTIC_CODE(0x0056eef0, nfs::memory::DeleteOwnedStorage<0x0056eef0, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056eee0>>);
NFS_BIND_CODE(0x0056ef30, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef30>);
NFS_DIAGNOSTIC_CODE(0x0056ef30, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef30>);
NFS_BIND_CODE(0x0056ef40, nfs::memory::DeleteOwnedStorage<0x0056ef40, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef30>>);
NFS_DIAGNOSTIC_CODE(0x0056ef40, nfs::memory::DeleteOwnedStorage<0x0056ef40, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef30>>);
NFS_BIND_CODE(0x0056ef80, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef80>);
NFS_DIAGNOSTIC_CODE(0x0056ef80, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef80>);
NFS_BIND_CODE(0x0056ef90, nfs::memory::DeleteOwnedStorage<0x0056ef90, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef80>>);
NFS_DIAGNOSTIC_CODE(0x0056ef90, nfs::memory::DeleteOwnedStorage<0x0056ef90, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ef80>>);
NFS_BIND_CODE(0x0056ed50, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed50>);
NFS_DIAGNOSTIC_CODE(0x0056ed50, nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed50>);
NFS_BIND_CODE(0x00580e00, nfs::memory::DeleteOwnedStorage<0x00580e00, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed50>>);
NFS_DIAGNOSTIC_CODE(0x00580e00, nfs::memory::DeleteOwnedStorage<0x00580e00, &nfs::frontend::RestoreCareerVisitorDispatch<0x0056ed50>>);

NFS_BIND_CODE(0x0056ef60, nfs::frontend::CountCareerRecord);
NFS_DIAGNOSTIC_CODE(0x0056ef60, nfs::frontend::CountCareerRecord);
