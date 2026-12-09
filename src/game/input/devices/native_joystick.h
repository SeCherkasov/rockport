#pragma once

#include "game/input/devices/native_device.h"

#include <cstddef>

namespace nfs::input {

struct __attribute__((may_alias)) NativeJoystickCapabilities {
    unsigned size;
    unsigned flags;
    unsigned unk_08;
    unsigned axes;
    unsigned buttons;
    unsigned hats;
    unsigned unk_18[5];
};

struct __attribute__((may_alias)) NativeJoystick {
    union {
        NativeDeviceConnection connection;
        struct {
            unsigned vtable;
            unsigned char unk_04[0x218];
            unsigned axisCount;
            unsigned hatCount;
            unsigned buttonCount;
            unsigned flags;
            unsigned supportedEffects;
            unsigned unk_230;
            unsigned x;
            unsigned y;
            unsigned z;
            unsigned buttons[128];
            unsigned rotationX;
            unsigned rotationY;
            unsigned rotationZ;
            unsigned sliders[2];
            unsigned hats[4];
            DeviceManager* manager;
            void* driver;
            NativeJoystickCapabilities capabilities;
            void* attachedEffect;
            unsigned unk_49c;
            unsigned connectedEventSent;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[0x218];
            unsigned field_21c;
            unsigned field_220;
            unsigned field_224;
            unsigned char pad_228[4];
            unsigned field_22c;
            unsigned char pad_230[4];
            unsigned field_234;
            unsigned field_238;
            unsigned field_23c;
            unsigned char pad_240[0x200];
            unsigned field_440;
            unsigned field_444;
            unsigned field_448;
            unsigned char pad_44c[0x18];
            void* field_464;
            void* field_468;
            unsigned field_46c;
            unsigned field_470;
            unsigned char pad_474[4];
            unsigned field_478;
            unsigned field_47c;
            unsigned field_480;
            unsigned char pad_484[0x14];
            unsigned field_498;
            unsigned field_49c;
            unsigned field_4a0;
        };
    };

    void Initialize(DeviceManager* owner, const void* const& specification);
    void Destroy();
    void* Delete(const unsigned& flags);
    static int NFS_THISCALL Poll(NativeJoystick* joystick);
    void* AttachEffect(const unsigned& request);
    void* AttachedEffect();
    static int RecordSupportedEffect(const void* info, void* reference);
};

static_assert(sizeof(NativeJoystickCapabilities) == 0x2c);
static_assert(sizeof(NativeJoystick) == 0x4a4);
static_assert(offsetof(NativeJoystick, axisCount) == 0x21c);
static_assert(offsetof(NativeJoystick, hatCount) == 0x220);
static_assert(offsetof(NativeJoystick, buttonCount) == 0x224);
static_assert(offsetof(NativeJoystick, flags) == 0x228);
static_assert(offsetof(NativeJoystick, supportedEffects) == 0x22c);
static_assert(offsetof(NativeJoystick, x) == 0x234);
static_assert(offsetof(NativeJoystick, buttons) == 0x240);
static_assert(offsetof(NativeJoystick, rotationX) == 0x440);
static_assert(offsetof(NativeJoystick, sliders) == 0x44c);
static_assert(offsetof(NativeJoystick, hats) == 0x454);
static_assert(offsetof(NativeJoystick, manager) == 0x464);
static_assert(offsetof(NativeJoystick, driver) == 0x468);
static_assert(offsetof(NativeJoystick, capabilities) == 0x46c);
static_assert(offsetof(NativeJoystick, attachedEffect) == 0x498);
static_assert(offsetof(NativeJoystick, unk_49c) == 0x49c);
static_assert(offsetof(NativeJoystick, connectedEventSent) == 0x4a0);

}  // namespace nfs::input
