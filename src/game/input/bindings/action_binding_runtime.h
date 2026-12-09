#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::input {

struct __attribute__((may_alias)) Binding {
    unsigned kind;
    // A keyboard scan code, or the pad-device index selected by the binding.
    union { unsigned dik; unsigned deviceIndex; };
    unsigned object;
};

struct __attribute__((may_alias)) ActionBinding {
    const char* name;
    Binding keyboard[2];
    Binding pad[2];
};

// Only the fields used by the registry are identified. Platform-device
// construction and ownership remain outside this prefix view.
struct __attribute__((may_alias)) DeviceRegistrationPrefix {
    unsigned unk_00;
    unsigned unk_04;
    unsigned kind;
    unsigned char unk_0c[0x108];
    char productName[0x104];
    void* platformDevice;
};

// The registry slots are separate native globals, not a single allocation.
struct DeviceRegistry {
    static void Initialize();
    static unsigned RegisterDevice(DeviceRegistrationPrefix* device);
    static unsigned DeviceHandleForKind(unsigned kind);
    static const char* NameForKind(unsigned kind);
    static void DrainEvents();
    static bool HasRegisteredGamepad();
    static unsigned char HasPadObjects();
    static void ProbePadNameSuffix();
};

struct __attribute__((may_alias)) ActionBindingTable {
    static ActionBindingTable& Global();
    ActionBinding& Record(unsigned index);
    static unsigned RestoreKeyboardDefaults();
    static unsigned __attribute__((naked, noipa)) NameHash(unsigned index);
    void ResetFromTemplate();
#if defined(__i386__)
    long double Evaluate(int action, int slot);
#endif
    void ApplyPadDefaults();

    // Profile payloads cover the first 19 actions, excluding name pointers.
    static constexpr unsigned kProfileBindingBytes = sizeof(Binding) * 4;
    static unsigned NFS_THISCALL __attribute__((noipa, no_icf)) ProfileBindingBytes(
        const void* device);
    static unsigned char* WriteProfile(unsigned char* cursor, unsigned char* end);
    static unsigned char* ReadProfile(unsigned char* cursor, unsigned char* end);

    static constexpr unsigned kActionCount = 76;
    ActionBinding actions[kActionCount];
};

inline constexpr unsigned kBoundActionCount = 24;
unsigned FindPadLayout(unsigned hash);
const Binding* PadLayout(unsigned layout, unsigned action);

static_assert(sizeof(Binding) == 0xc);
static_assert(offsetof(Binding, deviceIndex) == 4);
static_assert(offsetof(Binding, object) == 8);
#if defined(__i386__)
static_assert(sizeof(ActionBinding) == 0x34);
static_assert(offsetof(ActionBinding, keyboard) == 4);
static_assert(offsetof(ActionBinding, pad) == 0x1c);
static_assert(sizeof(ActionBindingTable) == 0xf70);
static_assert(offsetof(DeviceRegistrationPrefix, kind) == 8);
static_assert(offsetof(DeviceRegistrationPrefix, productName) == 0x114);
static_assert(offsetof(DeviceRegistrationPrefix, platformDevice) == 0x218);
static_assert(sizeof(DeviceRegistrationPrefix) == 0x21c);
#endif

}  // namespace nfs::input
