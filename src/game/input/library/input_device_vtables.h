#pragma once

#include "core/original_data/copy.h"

namespace nfs::input {

// Physical layouts published by the native Input constructors and destructors.
// The event-queue/device-buffer and event/effect-state tables have adjacent
// entry points one word apart and must stay in the same backing record.
struct InputDeviceVtables {
    NfsCodePtr manager[8];
    NfsCodePtr managerInterface[8];
    NfsCodePtr managerState[8];
    NfsCodePtr mouse[8];
    NfsCodePtr keyboard[8];
    NfsCodePtr joystick[8];
    NfsCodePtr effectEntry[9];
    NfsCodePtr eventQueueAndBuffer[9];
    NfsCodePtr connection[8];
    NfsCodePtr eventAndEffectState[10];
    NfsCodePtr nativeDeviceState[8];
    NfsCodePtr effectInterface[7];
};
static_assert(sizeof(InputDeviceVtables) == 0x18c);

enum class InputDeviceTable : unsigned {
    DeviceManager = offsetof(InputDeviceVtables, manager),
    DeviceManagerInterface = offsetof(InputDeviceVtables, managerInterface),
    DeviceManagerState = offsetof(InputDeviceVtables, managerState),
    NativeMouse = offsetof(InputDeviceVtables, mouse),
    NativeKeyboard = offsetof(InputDeviceVtables, keyboard),
    NativeJoystick = offsetof(InputDeviceVtables, joystick),
    DeviceEffectEntry = offsetof(InputDeviceVtables, effectEntry),
    DeviceEventQueue = offsetof(InputDeviceVtables, eventQueueAndBuffer),
    NativeDeviceConnection = offsetof(InputDeviceVtables, connection),
    DeviceEvent = offsetof(InputDeviceVtables, eventAndEffectState),
    NativeDeviceState = offsetof(InputDeviceVtables, nativeDeviceState),
    DeviceEffectInterface = offsetof(InputDeviceVtables, effectInterface),
    NativeDeviceBuffer = offsetof(InputDeviceVtables, eventQueueAndBuffer) + 1 * sizeof(NfsCodePtr),
    DeviceEffectState = offsetof(InputDeviceVtables, eventAndEffectState) + 1 * sizeof(NfsCodePtr),
};
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceManager) == 0x00);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceManagerInterface) == 0x20);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceManagerState) == 0x40);
static_assert(static_cast<unsigned>(InputDeviceTable::NativeMouse) == 0x60);
static_assert(static_cast<unsigned>(InputDeviceTable::NativeKeyboard) == 0x80);
static_assert(static_cast<unsigned>(InputDeviceTable::NativeJoystick) == 0xa0);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceEffectEntry) == 0xc0);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceEventQueue) == 0xe4);
static_assert(static_cast<unsigned>(InputDeviceTable::NativeDeviceConnection) == 0x108);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceEvent) == 0x128);
static_assert(static_cast<unsigned>(InputDeviceTable::NativeDeviceState) == 0x150);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceEffectInterface) == 0x170);
static_assert(static_cast<unsigned>(InputDeviceTable::NativeDeviceBuffer) == 0xe8);
static_assert(static_cast<unsigned>(InputDeviceTable::DeviceEffectState) == 0x12c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const InputDeviceVtables inputDeviceVtables __asm__("inputDeviceVtables");
#endif

inline unsigned InputDeviceVtableAddress(InputDeviceTable table) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&inputDeviceVtables) + static_cast<unsigned>(table);
#else
    return 0x008c2220u + static_cast<unsigned>(table);
#endif
}

}  // namespace nfs::input
