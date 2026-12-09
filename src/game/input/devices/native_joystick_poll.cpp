#include "game/input/devices/native_joystick.h"

#include "core/original.h"
#include "game/file/filesystem/platform_services.h"
#include "game/input/controller.h"
#include "game/input/devices/device_manager.h"
#include "game/input/events/device_event.h"
#include "game/input/events/device_event_queue.h"
#include "platform/input.h"

#include <cstdlib>

namespace nfs::input {
void* Fill_7f0fe0(void* block, int value, unsigned size);

namespace {

typedef unsigned RawWord __attribute__((may_alias));

unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

volatile RawWord& RetainedWord(void* base, unsigned offset) {
    return *reinterpret_cast<volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

bool StickMoved(unsigned current, unsigned previous) {
    constexpr int center = 32767;
    const int axis = static_cast<int>(current);
    return std::abs(axis - center) > 1 &&
           std::abs(axis - static_cast<int>(previous)) > 1;
}

bool HasGamepadActivity(const volatile NativeJoystick& previous, const unsigned char* sample) {
    if (StickMoved(ReadWord(sample, 0), previous.x) ||
        StickMoved(ReadWord(sample, 4), previous.y) ||
        StickMoved(ReadWord(sample, 0xc), previous.rotationX) ||
        StickMoved(ReadWord(sample, 0x10), previous.rotationY)) {
        return true;
    }
    for (unsigned hat = 0; hat < 4 && hat < previous.hatCount; ++hat) {
        const unsigned value = ReadWord(sample, 0x20 + hat * 4);
        if ((value & 0xffff) != 0xffff && value != previous.hats[hat]) {
            return true;
        }
    }
    for (unsigned button = 0; button < 128 && button < previous.buttonCount; ++button) {
        if ((sample[0x30 + button] & 0x80) != 0 && previous.buttons[button] == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace

int NFS_THISCALL NativeJoystick::Poll(NativeJoystick* joystick) {
    auto* const fields = static_cast<volatile NativeJoystick*>(joystick);
    void* device = fields->driver;
    if (device == nullptr) {
        controller::ProcessDeviceState(0x110u, nullptr, false);
        return 5;
    }
    const int polled = platform::input::PollDevice(device);
    device = fields->driver;
    if (polled < 0) {
        controller::ProcessDeviceState(0x110u, nullptr, false);
        const int pending = static_cast<int>(0x8007001eu);
        if (platform::input::AcquireDevice(device) == pending) {
            int answer;
            do {
                device = fields->driver;
                answer = platform::input::AcquireDevice(device);
                file::THREAD_yield(0u);
            } while (answer == pending);
        }
        return 0;
    }

    alignas(4) unsigned char state[0x110];
    const int result = platform::input::ReadDeviceState(device, sizeof state, state);
    controller::ProcessDeviceState(sizeof state, state, result == 0);
    if (result != 0) {
        return 6;
    }
    DeviceManager* const owner = fields->manager;
    DeviceEventQueue* const queue = static_cast<volatile DeviceManager*>(owner)->state.events;
    if (queue == nullptr) {
        return 0;
    }
    if (HasGamepadActivity(*fields, state)) {
        controller::NoteGamepadActivity();
    }

    DeviceEvent event;
    auto* const payload = static_cast<volatile DeviceEvent*>(&event);
    event.Initialize();
    Fill_7f0fe0(&event, 0, 0x24u);
    payload->device = reinterpret_cast<unsigned>(joystick);
    const unsigned tick = ::nfs::file::CurrentTick();
    const unsigned connected = fields->connectedEventSent;
    payload->tick = tick;
    if (connected == 0u) {
        payload->kind = 0u;
        queue->Post(&event);
        fields->connectedEventSent = 1u;
    }

    const unsigned currentX = ReadWord(state, 0u);
    const bool changedX = currentX != fields->x;
    const unsigned currentZ = ReadWord(state, 8u);
    const unsigned currentY = ReadWord(state, 4u);
    if (changedX || currentY != fields->y || currentZ != fields->z) {
        payload->controlIndex = 0u;
        fields->x = currentX;
        fields->z = currentZ;
        fields->y = currentY;
        payload->controlKind = 3u;
        payload->kind = 4u;
        queue->Post(&event);
    }

    const unsigned currentRotationX = ReadWord(state, 0xcu);
    const unsigned currentRotationZ = ReadWord(state, 0x14u);
    const unsigned currentRotationY = ReadWord(state, 0x10u);
    if (currentRotationX != fields->rotationX ||
        currentRotationY != fields->rotationY ||
        currentRotationZ != fields->rotationZ) {
        fields->rotationX = currentRotationX;
        fields->rotationY = currentRotationY;
        fields->rotationZ = currentRotationZ;
        payload->controlKind = 4u;
        payload->kind = 4u;
        queue->Post(&event);
    }

    for (unsigned slider = 0u; slider != 2u; ++slider) {
        const unsigned value = ReadWord(state, 0x18u + slider * 4u);
        volatile RawWord& retained = RetainedWord(joystick, 0x44cu + slider * 4u);
        if (value != retained) {
            retained = value;
            payload->controlIndex = slider;
            payload->controlKind = 5u;
            payload->kind = 4u;
            queue->Post(&event);
        }
    }
    for (unsigned hat = 0u; hat < fields->hatCount; ++hat) {
        const unsigned value = ReadWord(state, 0x20u + hat * 4u);
        volatile RawWord& retained = RetainedWord(joystick, 0x454u + hat * 4u);
        if (value != retained) {
            retained = value;
            payload->controlKind = 6u;
            payload->kind = 4u;
            payload->controlIndex = hat;
            queue->Post(&event);
        }
    }
    for (unsigned button = 0u; button < fields->buttonCount; ++button) {
        const unsigned value = *reinterpret_cast<const volatile unsigned char*>(
            reinterpret_cast<unsigned>(state) + 0x30u + button);
        volatile RawWord& retained = RetainedWord(joystick, 0x240u + button * 4u);
        if (value != retained) {
            retained = value;
            payload->kind = value != 0u ? 2u : 3u;
            payload->controlKind = 1u;
            payload->controlIndex = button;
            queue->Post(&event);
        }
    }
    event.Destroy();
    return 0;
}

}  // namespace nfs::input
