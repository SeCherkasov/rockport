#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::world {

struct LoadedRideConstructionArguments;

// Queue record built by 0x00752D20 and pooled by InitCarLoader (0x0073A350).
// Pool slots are 0x6D4 bytes. The opaque regions retain their original storage;
// this layout does not bound queue length or the aggregate texture request count.
struct LoadedRideInfo {
    void* next;
    void* previous;
    uint32_t reference_count;
    uint32_t load_state;
    uint32_t field_10;
    uint32_t seeded;
    uint32_t fresh;
    unsigned char ride_info[0x310];
    void* car_descriptor;
    unsigned char unk_330[0x18];
    void* loaded_car;
    void* loaded_wheel;
    void* loaded_skin;
    unsigned char unk_354[0x37c];
    uint32_t serial;

    // Original four argument cells stay borrowed across embedded construction.
    static LoadedRideInfo* NFS_THISCALL Construct(LoadedRideInfo*, const unsigned*,
                                                void*, void*, void*);
    static LoadedRideInfo* ConstructIncoming(LoadedRideInfo*,
                                            const volatile LoadedRideConstructionArguments*);
};

static_assert(offsetof(LoadedRideInfo, next) == 0x00);
static_assert(offsetof(LoadedRideInfo, previous) == 0x04);
static_assert(offsetof(LoadedRideInfo, reference_count) == 0x08);
static_assert(offsetof(LoadedRideInfo, load_state) == 0x0c);
static_assert(offsetof(LoadedRideInfo, field_10) == 0x10);
static_assert(offsetof(LoadedRideInfo, seeded) == 0x14);
static_assert(offsetof(LoadedRideInfo, fresh) == 0x18);
static_assert(offsetof(LoadedRideInfo, ride_info) == 0x1c);
static_assert(offsetof(LoadedRideInfo, car_descriptor) == 0x32c);
static_assert(offsetof(LoadedRideInfo, unk_330) == 0x330);
static_assert(offsetof(LoadedRideInfo, loaded_car) == 0x348);
static_assert(offsetof(LoadedRideInfo, loaded_wheel) == 0x34c);
static_assert(offsetof(LoadedRideInfo, loaded_skin) == 0x350);
static_assert(offsetof(LoadedRideInfo, unk_354) == 0x354);
static_assert(offsetof(LoadedRideInfo, serial) == 0x6d0);
static_assert(sizeof(LoadedRideInfo) == 0x6d4);

}  // namespace nfs::world
