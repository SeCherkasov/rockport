#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/garage/player_car_database_records.h"

namespace nfs::frontend {

// The existing 0x8CC8-byte FEPlayerCarDB image. Table methods borrow views
// into its prefix; no storage or lifetime is added by those views.
struct FEPlayerCarDB {
    static PlayerCarRecord* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        LookupRecord(const FEPlayerCarDB* self, unsigned key);
    static PlayerCarWideRow* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        WideRowByIndex(const FEPlayerCarDB* self, unsigned char index);

    PlayerCarRecord* RecordByIndex(int index) const {
        // A negative index is left to the native 32-bit address calculation.
        if (index >= 200) return nullptr;
        return reinterpret_cast<PlayerCarRecord*>(
            reinterpret_cast<unsigned>(this) +
            static_cast<unsigned>(index) * sizeof(PlayerCarRecord));
    }

    PlayerCarCareerRow* CareerRowByIndex(unsigned char index) const {
        constexpr unsigned careerRowsOffset = 0x8728u;
        constexpr unsigned lastCareerRow = 0x19u;
        if (index > lastCareerRow) return nullptr;
        auto* const row = reinterpret_cast<PlayerCarCareerRow*>(
            reinterpret_cast<unsigned>(this) + careerRowsOffset +
            index * sizeof(PlayerCarCareerRow));
        return row->index == 0xffu ? nullptr : row;
    }

    static unsigned __attribute__((noipa, force_align_arg_pointer)) DefaultCarKey();
    static void __attribute__((noipa, force_align_arg_pointer)) SelectShownCar();
    static PlayerCarWideRow* __attribute__((noipa, force_align_arg_pointer))
        CustomizationForName(const char* name);

    static void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        WriteImage(FEPlayerCarDB* self, void* buffer, unsigned unused);
    static void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ReadImage(FEPlayerCarDB* self, void* buffer, unsigned unused);

    PlayerCarWideRow* NFS_THISCALL ClaimWideRow();
    PlayerCarCareerRow* NFS_THISCALL CreateCareerRecord();
    unsigned NFS_THISCALL SumForKey(unsigned key, unsigned char which) const;
    void NFS_THISCALL BackupSoldCarHistory(unsigned char index);

    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) TotalBounty(FEPlayerCarDB* self);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) SumCareerCounter8CA4(FEPlayerCarDB* self);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) SumCareerCounter8CA6(FEPlayerCarDB* self);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) SumCareerRecords(FEPlayerCarDB* self);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) SumCareerRecordsByKind(FEPlayerCarDB* self, unsigned char kind);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) SumCareerRecords8A0750(FEPlayerCarDB* self);
    static void NFS_THISCALL __attribute__((naked, noipa)) BuildRideForPlayer(
        FEPlayerCarDB* self, unsigned key, unsigned unused, void* destination);
    static PlayerCarRecord* NFS_THISCALL __attribute__((naked, noipa)) CreateCar(
        FEPlayerCarDB* self, unsigned key, unsigned tag);
    static PlayerCarRecord* NFS_THISCALL __attribute__((naked, noipa)) CreateCustomCar(
        FEPlayerCarDB* self, unsigned key);
    static PlayerCarRecord* NFS_THISCALL __attribute__((naked, noipa)) CreateCareerCar(
        FEPlayerCarDB* self, unsigned key);
    static PlayerCarRecord* NFS_THISCALL __attribute__((naked, noipa)) CreatePresetCar(
        FEPlayerCarDB* self, const char* name);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Reset(
        FEPlayerCarDB* self);
    int NFS_THISCALL CountCareerCars() const;
    int NFS_THISCALL CountIdleCareerRows() const;
    static constexpr unsigned CustomCarTag = 0x000f0004u;
    int CountCustomCars() const;
    int NFS_THISCALL CountMatchingCars(unsigned mask) const;
    bool NFS_THISCALL Retire(unsigned key, unsigned mask, unsigned char fold);
    PlayerCarRecord* NFS_THISCALL PickMatchingRecord(unsigned mask);
    void NFS_THISCALL PublishRecord(unsigned key, void* source);
    bool NFS_THISCALL ReadCustomization(unsigned key, void* question);
    void NFS_THISCALL WriteCustomization(unsigned key, void* message);

private:
    static PlayerCarRecord* __attribute__((noipa, force_align_arg_pointer)) CreatePresetBorrowed(
        FEPlayerCarDB* self, volatile unsigned& nameThenKey);
    static PlayerCarRecord* __attribute__((noipa, force_align_arg_pointer)) CreateCustomBorrowed(
        FEPlayerCarDB* self, const volatile unsigned& key);
    static PlayerCarRecord* __attribute__((noipa, force_align_arg_pointer)) CreateCareerBorrowed(
        FEPlayerCarDB* self, const volatile unsigned& key);
    static PlayerCarRecord* __attribute__((noipa, force_align_arg_pointer)) CreateCarBorrowed(
        FEPlayerCarDB* self, unsigned key, const volatile unsigned& tag);
    static void __attribute__((noipa, force_align_arg_pointer)) BuildRideBorrowed(
        FEPlayerCarDB* self, unsigned key, void* const volatile& destination);

public:
    unsigned char pad_0[0x8ca0];
    int field_8ca0;
    unsigned short field_8ca4;
    unsigned short field_8ca6;
    unsigned short field_8ca8;
    unsigned short field_8caa;
    unsigned short field_8cac;
    unsigned short field_8cae;
    unsigned short field_8cb0;
    unsigned short field_8cb2;
    unsigned short field_8cb4;
    unsigned short field_8cb6;
    unsigned short field_8cb8;
    unsigned short field_8cba;
    unsigned short field_8cbc;
    unsigned short field_8cbe;
    unsigned short field_8cc0;
    unsigned short field_8cc2;
    unsigned short field_8cc4;
    unsigned short field_8cc6;
};

static_assert(offsetof(FEPlayerCarDB, field_8ca0) == 0x8ca0);
static_assert(offsetof(FEPlayerCarDB, field_8ca4) == 0x8ca4);
static_assert(offsetof(FEPlayerCarDB, field_8ca6) == 0x8ca6);
static_assert(offsetof(FEPlayerCarDB, field_8ca8) == 0x8ca8);
static_assert(offsetof(FEPlayerCarDB, field_8caa) == 0x8caa);
static_assert(offsetof(FEPlayerCarDB, field_8cac) == 0x8cac);
static_assert(offsetof(FEPlayerCarDB, field_8cae) == 0x8cae);
static_assert(offsetof(FEPlayerCarDB, field_8cb0) == 0x8cb0);
static_assert(offsetof(FEPlayerCarDB, field_8cb2) == 0x8cb2);
static_assert(offsetof(FEPlayerCarDB, field_8cb4) == 0x8cb4);
static_assert(offsetof(FEPlayerCarDB, field_8cb6) == 0x8cb6);
static_assert(offsetof(FEPlayerCarDB, field_8cb8) == 0x8cb8);
static_assert(offsetof(FEPlayerCarDB, field_8cba) == 0x8cba);
static_assert(offsetof(FEPlayerCarDB, field_8cbc) == 0x8cbc);
static_assert(offsetof(FEPlayerCarDB, field_8cbe) == 0x8cbe);
static_assert(offsetof(FEPlayerCarDB, field_8cc0) == 0x8cc0);
static_assert(offsetof(FEPlayerCarDB, field_8cc2) == 0x8cc2);
static_assert(offsetof(FEPlayerCarDB, field_8cc4) == 0x8cc4);
static_assert(offsetof(FEPlayerCarDB, field_8cc6) == 0x8cc6);

}  // namespace nfs::frontend
