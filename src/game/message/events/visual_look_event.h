#pragma once

#include <cstddef>

namespace nfs::lua {
struct ValueStack;
}

namespace nfs::message {

struct VisualLookEventEntries;

// The complete 32-byte ENISVisualLook arena record. Payload words retain their
// raw representation until the material override compares an amount as float.
struct __attribute__((may_alias)) VisualLookEvent {
    union { unsigned vtable; unsigned field_0; };
    union { unsigned bytes; unsigned field_4; };
    union { unsigned first; unsigned field_8; };
    union { unsigned second; unsigned field_c; };
    union { unsigned third; unsigned field_10; };
    union { unsigned fourth; int field_14; };
    union { unsigned firstAmountBits; float field_18; };
    union { unsigned secondAmountBits; float field_1c; };

    static VisualLookEvent* Initialize(void* storage, unsigned first,
                                      unsigned second, unsigned third,
                                      unsigned fourth, unsigned firstAmountBits,
                                      unsigned secondAmountBits);
    // Allocation precedes reading the native caller's incoming message cell.
    static VisualLookEvent* FromMessage(void* const volatile& message);
    static int FromLua(::nfs::lua::ValueStack* state);

private:
    friend struct VisualLookEventEntries;
    static VisualLookEvent* InitializeBorrowed(void* storage,
                                              volatile unsigned* words);
    void InitializeFields(volatile unsigned* words, volatile bool& armed);
    void ApplyLook(volatile unsigned* words);
    void ApplyMaterialOverrides(void* material);
};

static_assert(sizeof(VisualLookEvent) == 0x20);
static_assert(offsetof(VisualLookEvent, vtable) == 0x00);
static_assert(offsetof(VisualLookEvent, bytes) == 0x04);
static_assert(offsetof(VisualLookEvent, first) == 0x08);
static_assert(offsetof(VisualLookEvent, second) == 0x0c);
static_assert(offsetof(VisualLookEvent, third) == 0x10);
static_assert(offsetof(VisualLookEvent, fourth) == 0x14);
static_assert(offsetof(VisualLookEvent, firstAmountBits) == 0x18);
static_assert(offsetof(VisualLookEvent, secondAmountBits) == 0x1c);

}  // namespace nfs::message
