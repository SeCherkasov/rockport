#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/hud_numeric.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// HUD speed display: construction, digit publication, observer control and lifetime.
// Native primary/secondary tables are 0x008A21D4 and 0x008A21CC.
struct __attribute__((may_alias)) SpeedometerGroup {
    struct __attribute__((may_alias)) ObserverPrefix {
        unsigned table;
        void* registry;
    };

    SpeedometerGroup* Initialize(void* registry, const char* screen);

    unsigned SetSpeed(unsigned bits);
    void Update();
    void Destroy();
    SpeedometerGroup* Delete(unsigned flags);

    static SpeedometerGroup* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(SpeedometerGroup*, void* registry, const char* screen, void* unread);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        SetSpeedStorage(ObserverPrefix*, unsigned bits);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        UpdateStorage(SpeedometerGroup*, unsigned unread);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(SpeedometerGroup*);
    static SpeedometerGroup* NFS_THISCALL __attribute__((naked, noipa))
        DeleteStorage(SpeedometerGroup*, unsigned flags);
    static SpeedometerGroup* NFS_THISCALL __attribute__((naked, noipa))
        DeleteObserverStorage(ObserverPrefix*, unsigned flags);

private:
    SpeedometerGroup* __attribute__((noipa, force_align_arg_pointer)) InitializeBorrowed(
        volatile unsigned& registry, volatile unsigned& screen);
    SpeedometerGroup* DeleteBorrowed(const volatile unsigned& flags);
    static SpeedometerGroup* __attribute__((noipa, force_align_arg_pointer))
        InitializeBody(SpeedometerGroup*, volatile unsigned* registry, volatile unsigned* screen);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        SetSpeedBody(SpeedometerGroup*, const volatile unsigned* value);
    static SpeedometerGroup* __attribute__((noipa, force_align_arg_pointer))
        DeleteBody(SpeedometerGroup*, const volatile unsigned* flags);
    struct Destruction;
    static void DestroyArt(void* payload);
    static void UnwindDestruction(void* payload);
    struct Construction;
    void InitializePrefix(Construction& work);
    void BindArt(Construction& work);
    static void ConstructArt(void* payload);
    static void ReleaseConstructionStage(void* payload);
    static void UnwindConstruction(void* payload);

public:
    unsigned field_0;
    unsigned char pad_4[4];
    void* field_8;
    void* field_c;
    const char* field_10;
    unsigned char pad_14[4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[7];
    ObserverPrefix observer;
    void* unitsDigit;
    void* tensDigit;
    void* hundredsDigit;
    void* unitsCaption;
    // The setter publishes raw bits; presentation reads this cell as float.
    unsigned speedBits;
    unsigned char pad_4c[4];
};

static_assert(offsetof(SpeedometerGroup, field_0) == 0x0);
static_assert(offsetof(SpeedometerGroup, field_8) == 0x8);
static_assert(offsetof(SpeedometerGroup, field_c) == 0xc);
static_assert(offsetof(SpeedometerGroup, field_10) == 0x10);
static_assert(offsetof(SpeedometerGroup, field_18) == 0x18);
static_assert(offsetof(SpeedometerGroup, field_1c) == 0x1c);
static_assert(offsetof(SpeedometerGroup, field_20) == 0x20);
static_assert(offsetof(SpeedometerGroup, field_24) == 0x24);
static_assert(offsetof(SpeedometerGroup, field_28) == 0x28);
static_assert(offsetof(SpeedometerGroup, observer) == 0x30);
static_assert(offsetof(SpeedometerGroup, observer) +
              offsetof(SpeedometerGroup::ObserverPrefix, registry) == 0x34);
static_assert(offsetof(SpeedometerGroup, unitsDigit) == 0x38);
static_assert(offsetof(SpeedometerGroup, tensDigit) == 0x3c);
static_assert(offsetof(SpeedometerGroup, hundredsDigit) == 0x40);
static_assert(offsetof(SpeedometerGroup, unitsCaption) == 0x44);
static_assert(offsetof(SpeedometerGroup, speedBits) == 0x48);
static_assert(sizeof(SpeedometerGroup::ObserverPrefix) == 8);
static_assert(offsetof(SpeedometerGroup::ObserverPrefix, table) == 0);
static_assert(offsetof(SpeedometerGroup::ObserverPrefix, registry) == 4);
static_assert(sizeof(SpeedometerGroup) == 0x50);

}  // namespace nfs::frontend

#endif
