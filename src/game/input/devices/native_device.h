#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::input {

struct DeviceManager;

struct __attribute__((may_alias)) NativeDeviceState {
    union { unsigned vtable; unsigned field_0; };
    union { unsigned unk_04; unsigned field_4; };
    union { unsigned kind; unsigned field_8; };
    unsigned unk_0c;
    char instanceName[0x104];
    char productName[0x104];
    void* platformDevice;
    unsigned unk_21c[6];

    void Clear();
    void Initialize();
    void InitializeWithValues(const unsigned& first, const unsigned& kind);
    void Destroy();
    void* Delete(const unsigned& flags);
};

// The snapshot tail is deliberately not initialized by the common constructor.
struct __attribute__((may_alias)) NativeDeviceBuffer {
    union {
        NativeDeviceState state;
        struct { unsigned field_0; unsigned char pad_4[0x230]; };
    };
    unsigned char snapshot[0x230];

    void Initialize(unsigned first, unsigned kind);
    void Destroy();
    void* Delete(const unsigned& flags);
    unsigned char* Snapshot();
};

struct __attribute__((may_alias)) NativeDeviceConnection {
    union {
        NativeDeviceBuffer buffer;
        struct { unsigned field_0; unsigned char pad_4[0x460]; };
    };
    union { DeviceManager* manager; unsigned field_464; };
    union { void* driver; void* field_468; };

    void Initialize(unsigned kind, const unsigned& managerWord);
    void* Open(const void* descriptor, void* const& format);
    int Acquire();
    int Release();
    void Destroy();
    void* Delete(const unsigned& flags);
};

struct __attribute__((may_alias)) NativeMouseSample {
    unsigned x;
    unsigned y;
    unsigned z;
    unsigned char buttons[8];
};

struct __attribute__((may_alias)) NativeMouse {
    union {
        NativeDeviceConnection connection;
        struct {
            NativeDeviceState state;
            NativeMouseSample sample;
            unsigned char unk_248[0x21c];
            DeviceManager* manager;
            void* driver;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[0x230];
            unsigned field_234;
            unsigned field_238;
            unsigned field_23c;
            unsigned char pad_240[0x224];
            void* field_464;
            void* field_468;
        };
    };

    void Initialize(DeviceManager* owner, const void* const& descriptor);
    void Destroy();
    void* Delete(const unsigned& flags);
    int Poll();
};

struct __attribute__((may_alias)) NativeKeyboard {
    union {
        NativeDeviceConnection connection;
        struct {
            NativeDeviceState state;
            unsigned char keys[0x100];
            unsigned char unk_334[0x130];
            DeviceManager* manager;
            void* driver;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[0x230];
            unsigned char field_234;
            unsigned char pad_235[0x1c];
            unsigned char field_251;
            unsigned char pad_252[0xc];
            unsigned char field_25e;
            unsigned char pad_25f[0xb];
            unsigned char field_26a;
            unsigned char pad_26b[1];
            unsigned char field_26c;
            unsigned char pad_26d[0x64];
            unsigned char field_2d1;
            unsigned char pad_2d2[0x1a];
            unsigned char field_2ec;
            unsigned char pad_2ed[0x177];
            void* field_464;
            void* field_468;
        };
    };

    void Initialize(DeviceManager* owner, const void* const& descriptor);
    void Destroy();
    void* Delete(const unsigned& flags);
    static int NFS_THISCALL Poll(NativeKeyboard* keyboard);
    unsigned KeyState(unsigned key);
};

static_assert(sizeof(NativeDeviceState) == 0x234);
static_assert(offsetof(NativeDeviceState, instanceName) == 0x10);
static_assert(offsetof(NativeDeviceState, productName) == 0x114);
static_assert(offsetof(NativeDeviceState, platformDevice) == 0x218);
static_assert(offsetof(NativeDeviceState, unk_21c) == 0x21c);
static_assert(sizeof(NativeDeviceBuffer) == 0x464);
static_assert(offsetof(NativeDeviceBuffer, snapshot) == 0x234);
static_assert(sizeof(NativeDeviceConnection) == 0x46c);
static_assert(offsetof(NativeDeviceConnection, manager) == 0x464);
static_assert(offsetof(NativeDeviceConnection, driver) == 0x468);
static_assert(sizeof(NativeMouseSample) == 0x14);
static_assert(sizeof(NativeMouse) == 0x46c);
static_assert(offsetof(NativeMouse, sample) == 0x234);
static_assert(offsetof(NativeMouse, manager) == 0x464);
static_assert(offsetof(NativeMouse, field_468) == 0x468);
static_assert(sizeof(NativeKeyboard) == 0x46c);
static_assert(offsetof(NativeKeyboard, keys) == 0x234);
static_assert(offsetof(NativeKeyboard, manager) == 0x464);
static_assert(offsetof(NativeKeyboard, field_251) == 0x251);
static_assert(offsetof(NativeKeyboard, field_25e) == 0x25e);
static_assert(offsetof(NativeKeyboard, field_26a) == 0x26a);
static_assert(offsetof(NativeKeyboard, field_26c) == 0x26c);
static_assert(offsetof(NativeKeyboard, field_2d1) == 0x2d1);
static_assert(offsetof(NativeKeyboard, field_2ec) == 0x2ec);
static_assert(offsetof(NativeKeyboard, field_468) == 0x468);

}  // namespace nfs::input
