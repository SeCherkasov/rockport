#pragma once
#include <cstddef>
namespace nfs::attrib { struct Collection; }
namespace nfs::message {
struct InputDeviceValues;
struct InputBinding {
    InputBinding* next;
    InputBinding* previous;
    unsigned kind;
    float lowerThreshold;
    float upperDeadzone;
    unsigned action;
    int deviceIndex;
    float previousValue;
    float currentValue;
};
struct InputMapping {
    static InputMapping* Construct(void* storage, void* device, attrib::Collection* collection);
    void Clear();
    void Destroy();
    void ResetValues();
    void RefreshValues(void* device);
    void RefreshValues(InputDeviceValues& device);

    unsigned allocatorState;
    InputBinding* sentinel;
    unsigned size;
};
#if defined(__i386__)
static_assert(sizeof(InputBinding) == 0x24);
static_assert(offsetof(InputBinding, kind) == 8);
static_assert(offsetof(InputBinding, action) == 0x14);
static_assert(offsetof(InputBinding, deviceIndex) == 0x18);
static_assert(offsetof(InputBinding, previousValue) == 0x1c);
static_assert(offsetof(InputBinding, currentValue) == 0x20);
static_assert(sizeof(InputMapping) == 12);
static_assert(offsetof(InputMapping, sentinel) == 4);
static_assert(offsetof(InputMapping, size) == 8);
#endif
}
