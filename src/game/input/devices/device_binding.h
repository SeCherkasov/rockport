#pragma once

#include <cstddef>

namespace nfs::input {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern void* directInputDriver __asm__("directInputDriver");
#endif

struct DeviceCapabilities {
    unsigned joystick[2];
    unsigned driving[2];
    unsigned gamepad[2];
    unsigned productC291[2];
    unsigned productC218[2];
};

struct __attribute__((may_alias)) NativeDeviceId {
    unsigned firstWord;
    unsigned char unk_04[0x0c];
};

struct __attribute__((may_alias)) DeviceInstance {
    unsigned size;
    NativeDeviceId instanceId;
    NativeDeviceId productId;
    unsigned type;
    unsigned char unk_28[0x21c];
};

// Only the observed prefix of the foreign enumeration record is described.
struct __attribute__((may_alias)) DeviceObjectView {
    unsigned char unk_00[0x18];
    unsigned type;
    unsigned char flags;
    unsigned char unk_1d[3];
};

struct DevicePropertyHeader {
    unsigned size;
    unsigned headerSize;
    unsigned object;
    unsigned how;
};

struct DevicePropertyDword {
    DevicePropertyHeader header;
    unsigned value;
};

struct DevicePropertyRange {
    DevicePropertyHeader header;
    int minimum;
    int maximum;
};

struct DeviceEnumeration {
    [[gnu::always_inline]] static inline void*& DriverSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return directInputDriver;
#else
        return *reinterpret_cast<void**>(0x00982d14u);
#endif
    }

    [[gnu::always_inline]] static inline void* volatile& VolatileDriverSlot() {
        return DriverSlot();
    }

    static void* volatile* EnumeratedDevices() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return enumeratedDevices_;
#else
        return reinterpret_cast<void* volatile*>(0x0093df00u);
#endif
    }

    static volatile unsigned& ForceAxisCount(unsigned channel);
    static volatile unsigned& JoystickClass(unsigned channel);
    static int OpenDriver();
    static unsigned OpenEnumeratedDevice(const DeviceInstance* instance);
    static unsigned OnDevice(const DeviceInstance* instance);
    static int Configure(void* window);
    static unsigned SetAxisRange(const DeviceObjectView* object, void* device);
    static unsigned OnAxis(const DeviceObjectView* object, void* device);
    static int CountForceAxis(const DeviceObjectView* object, unsigned* count);

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static void* enumeratedDevices_[2];
#endif
};

static_assert(sizeof(DeviceCapabilities) == 0x28);
static_assert(offsetof(DeviceCapabilities, driving) == 8);
static_assert(offsetof(DeviceCapabilities, gamepad) == 0x10);
static_assert(offsetof(DeviceCapabilities, productC291) == 0x18);
static_assert(offsetof(DeviceCapabilities, productC218) == 0x20);
static_assert(sizeof(NativeDeviceId) == 0x10);
static_assert(sizeof(DeviceInstance) == 0x244);
static_assert(offsetof(DeviceInstance, instanceId) == 4);
static_assert(offsetof(DeviceInstance, productId) == 0x14);
static_assert(offsetof(DeviceInstance, type) == 0x24);
static_assert(sizeof(DeviceObjectView) == 0x20);
static_assert(offsetof(DeviceObjectView, type) == 0x18);
static_assert(offsetof(DeviceObjectView, flags) == 0x1c);
static_assert(sizeof(DevicePropertyHeader) == 0x10);
static_assert(sizeof(DevicePropertyDword) == 0x14);
static_assert(offsetof(DevicePropertyDword, value) == 0x10);
static_assert(sizeof(DevicePropertyRange) == 0x18);
static_assert(offsetof(DevicePropertyRange, minimum) == 0x10);
static_assert(offsetof(DevicePropertyRange, maximum) == 0x14);

}  // namespace nfs::input
