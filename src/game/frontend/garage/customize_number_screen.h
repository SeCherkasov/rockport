#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/heat_meter_panel.h"

namespace nfs::sweep51 {
void NFS_THISCALL Step_7be290(void*, int);
}
namespace nfs::frontend {

// Observed external garage record. Link cells and untouched padding keep their
// original representation; this screen does not own the record provider.
struct __attribute__((may_alias)) NumberPartRecord {
    unsigned table;
    void* next;
    void* previous;
    void* part;
    unsigned slot;
    unsigned key;
    unsigned kind;
    unsigned char unk_1c;
    unsigned char unk_1d[3];
    unsigned flags;
    unsigned cost;
    unsigned char unk_28;
    unsigned char unk_29[3];
};
struct NumberPartRing { void* next; void* previous; };

struct __attribute__((may_alias)) CustomizeNumberScreen {
    union {
        struct {
            BaseScreen base;
            NumberPartRing leftParts;
            NumberPartRing rightParts;
            NumberPartRecord* selectedLeft;
            NumberPartRecord* selectedRight;
            unsigned category;
            int subcategory;
            short leftDigit;
            short rightDigit;
            unsigned char leftActive;
            unsigned char unk_51[3];
            HeatMeterPanel details;
        };
        struct {
            unsigned char pad_0[0x10]; unsigned field_10;
            unsigned char pad_14[0x18]; unsigned char* field_2c;
            unsigned char pad_30[4]; unsigned char* field_34;
            unsigned char pad_38[0xc]; unsigned field_44; unsigned field_48;
            short field_4c; short field_4e; unsigned char field_50;
            unsigned char pad_51[0x10]; unsigned char field_61;
        };
    };

    CustomizeNumberScreen* Initialize(void* record);
    void Destroy();
    static CustomizeNumberScreen* Create(void* record);
    void BuildNumberLists();
    void Step(int direction);
    void ClearMarkedSelections();
    void Refresh();
    void HandleMessage(unsigned message);
    static void NFS_THISCALL RouteMessage(CustomizeNumberScreen*, unsigned message, unsigned, unsigned, unsigned);

private:
    static CustomizeNumberScreen* CreateArgument(void* const& record);
    void StepArgument(const int& direction);
    friend void NFS_THISCALL ::nfs::sweep51::Step_7be290(void*, int);
};
static_assert(sizeof(NumberPartRecord) == 0x2c);
static_assert(offsetof(NumberPartRecord, next) == 4);
static_assert(offsetof(NumberPartRecord, flags) == 0x20);
static_assert(sizeof(CustomizeNumberScreen) == 0xb4);
static_assert(offsetof(CustomizeNumberScreen, leftParts) == 0x2c);
static_assert(offsetof(CustomizeNumberScreen, rightParts) == 0x34);
static_assert(offsetof(CustomizeNumberScreen, selectedLeft) == 0x3c);
static_assert(offsetof(CustomizeNumberScreen, selectedRight) == 0x40);
static_assert(offsetof(CustomizeNumberScreen, details) == 0x54);
static_assert(offsetof(CustomizeNumberScreen, field_10) == 0x10);
static_assert(offsetof(CustomizeNumberScreen, field_2c) == 0x2c);
static_assert(offsetof(CustomizeNumberScreen, field_34) == 0x34);
static_assert(offsetof(CustomizeNumberScreen, field_44) == 0x44);
static_assert(offsetof(CustomizeNumberScreen, field_48) == 0x48);
static_assert(offsetof(CustomizeNumberScreen, field_4c) == 0x4c);
static_assert(offsetof(CustomizeNumberScreen, field_4e) == 0x4e);
static_assert(offsetof(CustomizeNumberScreen, field_50) == 0x50);
static_assert(offsetof(CustomizeNumberScreen, field_61) == 0x61);
}  // namespace nfs::frontend
