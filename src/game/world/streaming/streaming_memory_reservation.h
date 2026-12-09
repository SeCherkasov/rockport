#pragma once

#include "core/original.h"

namespace nfs::world {
struct TSMemoryPool;
struct __attribute__((may_alias)) StreamingMemoryReservationArguments {
    unsigned bytes;
    const char* name;
    unsigned bestFit;
    unsigned fromFront;
    unsigned place;
};

class StreamingMemoryReservation {
public:
    explicit StreamingMemoryReservation(TSMemoryPool& owner) : owner_(owner) {}
    unsigned Reserve(volatile StreamingMemoryReservationArguments& incoming);
private:
    TSMemoryPool& owner_;
};

unsigned NFS_THISCALL ReserveStreamingMemory(
    void* owner, unsigned bytes, const char* name,
    unsigned bestFit, unsigned fromFront, unsigned place);
}  // namespace nfs::world
