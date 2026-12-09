#pragma once

#include <cstddef>

namespace nfs::lua { struct ValueStack; }

namespace nfs::anim {

struct WorldAnimationEventEntries;

// A 32-byte arena record; the final eight bytes have no established payload.
struct __attribute__((may_alias)) WorldAnimationEvent {
    union { unsigned vtable; unsigned field_0; };
    union { unsigned bytes; unsigned field_4; };
    union { const char* name; const char* field_8; };
    union { unsigned timeBits; unsigned char pad_c[4]; };
    union { unsigned pause; int field_10; };
    union { unsigned stop; int field_14; };
    unsigned char unk_18[8];

    static WorldAnimationEvent* Initialize(void* storage, unsigned name,
                                            unsigned timeBits, unsigned pause,
                                            unsigned stop);
    // The native constructor borrows all four physical incoming stack words.
    static WorldAnimationEvent* InitializeBorrowed(void* storage,
                                                    volatile unsigned* words)
        __attribute__((noinline, noipa));
    // The return carries incidental native EAX, including 0x20 for null.
    static WorldAnimationEvent* FromMessage(void* const volatile& message);
    static int FromLua(::nfs::lua::ValueStack* state);

private:
    friend struct WorldAnimationEventEntries;
    const char* InitializeFields(volatile unsigned* words, volatile bool& armed);
    void ApplyAnimation(const char* capturedName);
};

static_assert(sizeof(WorldAnimationEvent) == 0x20);
static_assert(offsetof(WorldAnimationEvent, timeBits) == 0x0c);
static_assert(offsetof(WorldAnimationEvent, stop) == 0x14);
static_assert(offsetof(WorldAnimationEvent, unk_18) == 0x18);

}  // namespace nfs::anim
