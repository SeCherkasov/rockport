#pragma once

#include "core/original.h"
#include "game/input/devices/action_device_base.h"
#include "game/input/devices/padbindings.h"

#include <cstddef>

namespace nfs::input {

struct VehicleForceFeedback;

struct __attribute__((may_alias)) ActionDeviceInterface {
    unsigned vtable;
    void* registrationList;

    void PauseForSimulation();
};

// Only the two commands used by the simulation pause sequence are observed.
// Their individual meanings and the rest of this interface remain external.
struct __attribute__((may_alias)) ActionDevicePauseTable {
    void* unknown00;
    using Command = void NFS_THISCALL(ActionDeviceInterface*);
    Command* unknown04;
    void* unknown08;
    Command* unknown0c;
};
static_assert(offsetof(ActionDevicePauseTable, unknown04) == 4);
static_assert(offsetof(ActionDevicePauseTable, unknown0c) == 0xc);

inline void ActionDeviceInterface::PauseForSimulation() {
    auto* const fields = static_cast<volatile ActionDeviceInterface*>(this);
    const auto* const first =
        reinterpret_cast<const volatile ActionDevicePauseTable*>(fields->vtable);
    first->unknown04(this);
    // The first command may install another table on the held interface.
    const auto* const second =
        reinterpret_cast<const volatile ActionDevicePauseTable*>(fields->vtable);
    second->unknown0c(this);
}

// Action frames and binding capture share this allocation and its registry.
struct __attribute__((may_alias)) ActionDevice {
    static ActionDevice* Create(unsigned channel);
    void Initialize(unsigned channel);
    void Destroy();
    void* Delete(const unsigned& flags);
    static void* NFS_THISCALL DeleteEntry(ActionDevice*, unsigned)
        __attribute__((naked, noipa));
    static void* NFS_THISCALL DeleteBindingInterfaceEntry(ActionDeviceInterface*, unsigned)
        __attribute__((naked, noipa));
    void Update();
    void ResetActions();
    void PollBindingCapture();
    void AssignBinding(const void* context, const Binding& value);
    unsigned char CaptureDeviceReading(void* request);
    bool AssignButton(void* request);
    unsigned char FeedbackReady();
    static unsigned NFS_THISCALL ActionCount(ActionDevice* device);
    static ActionDeviceInterface* NFS_THISCALL BindingInterfaceOrNull(ActionDevice* device);
    static VehicleForceFeedback* NFS_THISCALL Feedback(ActionDevice* device);

    unsigned vtable;
    sim::InterfaceRegistry registrationStorage;
    unsigned unknown14;
    ActionRow* rows;
    float* previousValues;
    float* currentValues;
    union { unsigned channel; unsigned field_24; };
    union { float valueScale; float field_28; };
    ActionDeviceInterface bindingInterface;
    ActionRow rowStorage[0x100];
    float previousStorage[0x100];
    float currentStorage[0x100];
    unsigned unk_1834;
    unsigned count;
    union { unsigned char capturingBinding; unsigned char field_183c; };
    unsigned char unk_183d[3];
    union { unsigned captureMode; unsigned field_1840; };
    union { unsigned selectedSlot; unsigned field_1844; };
    union { unsigned selectedAction; unsigned field_1848; };
    union { VehicleForceFeedback* feedback; void* field_184c; };
    unsigned char unk_1850[8];
};

static_assert(sizeof(ActionDeviceInterface) == 8);
static_assert(sizeof(ActionDevice) == 0x1858);
static_assert(offsetof(ActionDevice, rows) == 0x18);
static_assert(offsetof(ActionDevice, previousValues) == 0x1c);
static_assert(offsetof(ActionDevice, currentValues) == 0x20);
static_assert(offsetof(ActionDevice, channel) == 0x24);
static_assert(offsetof(ActionDevice, valueScale) == 0x28);
static_assert(offsetof(ActionDevice, bindingInterface) == 0x2c);
static_assert(offsetof(ActionDevice, rowStorage) == 0x34);
static_assert(offsetof(ActionDevice, previousStorage) == 0x1034);
static_assert(offsetof(ActionDevice, currentStorage) == 0x1434);
static_assert(offsetof(ActionDevice, count) == 0x1838);
static_assert(offsetof(ActionDevice, capturingBinding) == 0x183c);
static_assert(offsetof(ActionDevice, captureMode) == 0x1840);
static_assert(offsetof(ActionDevice, selectedSlot) == 0x1844);
static_assert(offsetof(ActionDevice, selectedAction) == 0x1848);
static_assert(offsetof(ActionDevice, feedback) == 0x184c);
static_assert(offsetof(ActionDevice, unk_1850) == 0x1850);
static_assert(offsetof(ActionDevice, bindingInterface) == sizeof(ActionDeviceBase));

}  // namespace nfs::input
