#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
struct DrawHeli;

// Borrowed request/result packet supplied by the service task.
struct __attribute__((may_alias)) HeliServiceRecord {
    unsigned unk_00;
    unsigned char volatile enabled;
    unsigned char unk_05[3];
    unsigned volatile value;
    float volatile firstSample;
    float volatile secondSample;
};
static_assert(offsetof(HeliServiceRecord, enabled) == 4);
static_assert(offsetof(HeliServiceRecord, value) == 8);
static_assert(offsetof(HeliServiceRecord, firstSample) == 0xc);
static_assert(offsetof(HeliServiceRecord, secondSample) == 0x10);
static_assert(sizeof(HeliServiceRecord) == 0x14);

// Services the record through the helicopter's current owner and interface.
class HeliService {
public:
    static void NFS_THISCALL FillRecord(void* behavior, HeliServiceRecord* record);
    static bool NFS_THISCALL OnService(void* behavior, void* task,
                                     HeliServiceRecord* record);

private:
    explicit HeliService(void* behavior);
    void ApplyRecord(HeliServiceRecord* record);
    void* CacheRequest(const HeliServiceRecord& record);
    void PublishSamples(void* firstSource, HeliServiceRecord& record);
    bool ModelSuppressesService() const;
    static bool ServiceArguments(void* behavior, volatile unsigned* arguments);

    DrawHeli* const state_;
};
}  // namespace nfs::car
