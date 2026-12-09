#include "game/frontend/database/frontend_database.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/hook.h"

namespace nfs::frontend {

void cFrontendDatabase_Record::InitializeForCar(void* car) volatile {
    field_3 = 3;
    field_4 = 1;
    field_5 = 1;
    field_6 = 1;
    field_7 = 1;
    field_8 = 0;
    field_1 = 0;
    field_0 = 2;
    field_2 = 0;
    // Native clears both words before publishing the replacement key.
    field_c = nullptr;
    field_10 = nullptr;
    field_c = car;
    field_9 = 3;
    field_10 = car;
}

void cFrontendDatabase_Record::ReplaceCar(void* previous, void* car) volatile {
    if (field_c == previous) field_c = car;
    // Both native arms replace the first slot, including a second-only match.
    if (field_10 == previous) field_c = car;
}

void NFS_THISCALL cFrontendDatabase::DefaultRaceSettings(cFrontendDatabase* self) {
    void* const car = reinterpret_cast<void*>(FEPlayerCarDB::DefaultCarKey());
    for (unsigned index = 0; index != 11; ++index) {
        volatile cFrontendDatabase_Record& record = self->DefaultRaceRecord(index);
        record.InitializeForCar(car);
    }
    // The shifted record view is the same storage used by the constructor.
    const unsigned char carried =
        static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(3)).field_3;
    static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(0)).field_0 = 1;
    static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(2)).field_0 = 1;
    static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(5)).field_0 = 1;
    static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(4)).field_0 = 1;
    static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(3)).field_0 = carried;
    static_cast<volatile cFrontendDatabase_Record&>(self->DefaultRaceRecord(4)).field_3 = 0;
}

void cFrontendDatabase::RetargetRaceCarsBorrowed(
    cFrontendDatabase* self, void* const volatile* previousIncoming) {
    void* const car = reinterpret_cast<void*>(FEPlayerCarDB::DefaultCarKey());
    // The public argument is consumed after the callback, as at 58FF3B.
    void* const previous = *previousIncoming;
    for (unsigned index = 0; index != 11; ++index) {
        volatile cFrontendDatabase_Record& record = self->DefaultRaceRecord(index);
        record.ReplaceCar(previous, car);
    }
}

void NFS_THISCALL cFrontendDatabase::RetargetRaceCars(cFrontendDatabase*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&cFrontendDatabase::RetargetRaceCarsBorrowed) : "memory");
}
}

NFS_BIND_CODE(0x0058fea0, nfs::frontend::cFrontendDatabase::DefaultRaceSettings);
NFS_DIAGNOSTIC_CODE(0x0058fea0, nfs::frontend::cFrontendDatabase::DefaultRaceSettings);
NFS_BIND_CODE(0x0058ff30, nfs::frontend::cFrontendDatabase::RetargetRaceCars);
NFS_DIAGNOSTIC_CODE(0x0058ff30, nfs::frontend::cFrontendDatabase::RetargetRaceCars);
