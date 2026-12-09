#pragma once

#include <cstddef>

namespace nfs::car {

// Shared observed record prefix. Arena capacity and the remaining record are external.
struct __attribute__((may_alias)) SimpleBodyState {
    union {
        struct {
            float orientation[4];
            float position[3];
            unsigned char unknown_1c;
        };
        struct {
            unsigned char pad_0[0x1d];
            union { unsigned char slotIndex; unsigned char slot_index; };
            unsigned short flags;
        };
    };
    float linearVelocity[3];
    unsigned unknown_2c;
    float angularVelocity[3];
};

// Interface at +0x50 of SimpleRigidBody, table 0x008AC62C.
struct __attribute__((may_alias)) SimpleBodyStatusInterface {
    unsigned char pad_0[0x10];
    union { SimpleBodyState** recordHolder; SimpleBodyState** field_10; };

    unsigned IsFlag0Clear() const;
    unsigned IsFlag1Clear() const;
    unsigned IsFlag8Set() const;
    void* ParallelEntry() const;

private:
    const volatile SimpleBodyState* CurrentRecord() const;
};

// Interface at +0x48, table 0x008AC548. Only the observed prefix is described.
struct __attribute__((may_alias)) SimpleBodyMotionInterface {
    void* table;
    unsigned char unknown_04[0x14];
    SimpleBodyState** recordHolder;

    void* ForwardedInterface();
    unsigned SlotIndex() const;
};

static_assert(offsetof(SimpleBodyState, slotIndex) == 0x1d);
static_assert(offsetof(SimpleBodyState, slot_index) == 0x1d);
static_assert(offsetof(SimpleBodyState, flags) == 0x1e);
static_assert(offsetof(SimpleBodyState, orientation) == 0);
static_assert(offsetof(SimpleBodyState, position) == 0x10);
static_assert(offsetof(SimpleBodyState, linearVelocity) == 0x20);
static_assert(offsetof(SimpleBodyState, angularVelocity) == 0x30);
static_assert(sizeof(SimpleBodyState) == 0x3c);
static_assert(offsetof(SimpleBodyStatusInterface, recordHolder) == 0x10);
static_assert(offsetof(SimpleBodyStatusInterface, field_10) == 0x10);
static_assert(sizeof(SimpleBodyStatusInterface) == 0x10 + sizeof(void*));
static_assert(offsetof(SimpleBodyMotionInterface, table) == 0);
static_assert(offsetof(SimpleBodyMotionInterface, recordHolder) ==
              (sizeof(void*) == 4 ? 0x18 : 0x20));
static_assert(sizeof(SimpleBodyMotionInterface) ==
              (sizeof(void*) == 4 ? 0x1c : 0x28));

}  // namespace nfs::car
