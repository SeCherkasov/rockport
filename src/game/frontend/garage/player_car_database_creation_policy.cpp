#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"

#include "core/hook.h"

namespace nfs::frontend {
namespace {
constexpr unsigned CareerCarTag = 0xf0002u;
constexpr int CustomCarLimit = 20;
constexpr int CareerCarLimit = 25;

PlayerCarRecord* CreateUnderLimit(FEPlayerCarDB* database,
                                 const volatile unsigned& key,
                                 unsigned tag, int limit) {
    if (database->CountMatchingCars(tag) >= limit) return nullptr;
    return FEPlayerCarDB::CreateCar(database, key, tag); // Read original S4 only below cap.
}

void AttachCareerRow(PlayerCarRecord* car, PlayerCarCareerRow* career) {
    const unsigned char index = static_cast<volatile PlayerCarCareerRow*>(career)->index;
    static_cast<volatile PlayerCarRecord*>(car)->careerIndex = index;
}

void AbandonCareerCar(FEPlayerCarDB* database, PlayerCarRecord* car) {
    // Claim failure reads the selector afresh and permits the native extra row75.
    const unsigned char index = static_cast<volatile PlayerCarRecord*>(car)->wideIndex;
    unsigned customization = 0;
    if (index <= 75u) {
        customization = reinterpret_cast<unsigned>(database) + 0xfa0u +
            static_cast<unsigned>(index) * sizeof(PlayerCarWideRow);
    }
    // Native keeps the low-address write for an invalid selector; no repair policy.
    *reinterpret_cast<volatile unsigned char*>(customization + 0x194u) = 0xffu;
    static_cast<volatile PlayerCarRecord*>(car)->key = 0xffffffffu;
}
} // namespace

PlayerCarRecord* FEPlayerCarDB::CreateCustomBorrowed(
        FEPlayerCarDB* self, const volatile unsigned& key) {
    return CreateUnderLimit(self, key, CustomCarTag, CustomCarLimit);
}

PlayerCarRecord* FEPlayerCarDB::CreateCareerBorrowed(
        FEPlayerCarDB* self, const volatile unsigned& key) {
    PlayerCarRecord* const car = CreateUnderLimit(self, key, CareerCarTag, CareerCarLimit);
    if (car == nullptr) return nullptr;
    PlayerCarCareerRow* const career = self->CreateCareerRecord();
    if (career != nullptr) {
        AttachCareerRow(car, career);
        return car;
    }
    AbandonCareerCar(self, car);
    return nullptr;
}

// Whole599CF0..599D1C and599D20..599DA5: thiscall1/full pointer or null/RET4.
// Only late original public S4 is borrowed; no native private-frame identity.
PlayerCarRecord* NFS_THISCALL FEPlayerCarDB::CreateCustomCar(FEPlayerCarDB*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&CreateCustomBorrowed) : "memory");
}
PlayerCarRecord* NFS_THISCALL FEPlayerCarDB::CreateCareerCar(FEPlayerCarDB*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&CreateCareerBorrowed) : "memory");
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00599cf0, nfs::frontend::FEPlayerCarDB::CreateCustomCar);
NFS_DIAGNOSTIC_CODE(0x00599cf0, nfs::frontend::FEPlayerCarDB::CreateCustomCar);
NFS_BIND_CODE(0x00599d20, nfs::frontend::FEPlayerCarDB::CreateCareerCar);
NFS_DIAGNOSTIC_CODE(0x00599d20, nfs::frontend::FEPlayerCarDB::CreateCareerCar);
