#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::input {

struct __attribute__((may_alias)) PlayerControlValues {
    unsigned banking;
    unsigned steering;
    unsigned steeringVertical;
    unsigned strafeVertical;
    unsigned strafeHorizontal;
    unsigned gas;
    unsigned brake;
    unsigned handBrake;
    unsigned char unk_20;
    unsigned char nos;
    unsigned char unk_22[2];
};

struct __attribute__((may_alias)) PlayerControls {
    void Register(void* registry);
    void Unregister(void* registry);
    void InitializeValues();
    void Clear();
    void SetSteering(unsigned word);
    void SetGas(unsigned word);
    void SetBrake(unsigned word);
    PlayerControlValues* Values();
    void SetHandBrake(unsigned word);
    bool HasHandBrake() const;
    static void NFS_THISCALL SetFlag(PlayerControls*, unsigned char)
        __attribute__((naked, noipa));
    unsigned char FlagIsSet() const;
    void SetSteeringVertical(unsigned word);
    void SetBanking(unsigned word);
    long double Banking() const;
    void SetNOS(unsigned char on);

    unsigned table;
    void* list;
    PlayerControlValues values;
};

struct __attribute__((may_alias)) PlayerInput {
    // Native scalar deletion takes the flags word by value.
    static void* NFS_THISCALL DeleteScalar(void* self, unsigned flags)
        __attribute__((force_align_arg_pointer));

    void Initialize(void* parameters);
    void Destroy();
    PlayerInput* Delete(const unsigned& flags);
    static PlayerInput* CreateStamped(unsigned parameters);
    void SetStrafeVertical(unsigned word);
    void SetStrafeHorizontal(unsigned word);

    union {
        struct {
            unsigned vtable;
            unsigned unk_04;
            unsigned secondaryTable;
            unsigned char unk_0c[0x28];
            void* owner;
            unsigned char unk_38[0x10];
            PlayerControls controls;
        };
        // Compatibility names for unchanged physical consumers.
        struct {
            unsigned field_0;
            unsigned char pad_4[4];
            unsigned field_8;
            unsigned char pad_c[0x44];
            unsigned field_50;
            unsigned field_54;
            unsigned field_58;
            unsigned field_5c;
            unsigned field_60;
            unsigned field_64;
            unsigned field_68;
            unsigned field_6c;
            unsigned char field_70;
            unsigned char field_71;
        };
    };
};

static_assert(sizeof(PlayerControlValues) == 0x24);
static_assert(sizeof(PlayerControls) == 0x2c);
static_assert(offsetof(PlayerControls, values) == 8);
static_assert(sizeof(PlayerInput) == 0x74);
static_assert(offsetof(PlayerInput, owner) == 0x34);
static_assert(offsetof(PlayerInput, controls) == 0x48);
static_assert(offsetof(PlayerInput, field_70) == 0x70);

}  // namespace nfs::input
