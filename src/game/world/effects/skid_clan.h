#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// The pooled zTrack clan shared by the skid-set ring, spatial lookup and
// drawing operations. This is a proven prefix, not a total allocation size.
struct SkidClan {
    static void* InitializePool();
    static void DrainPool();
    static void ShutdownPool();

    static void* FindOrCreate(const float* position);
    static void Draw(void* view, void* clan);
    // Cull and draw the clan ring, refreshing eligible aged memberships.
    static void DrawVisible(void* view);
    static void* NFS_THISCALL Initialize(void* storage, const float* position,
                                        unsigned key);
    static void NFS_THISCALL Destroy(void* storage);

    void* next;
    void* previous;
    void* firstSetNode;
    void* lastSetNode;
    unsigned gridKey;
    unsigned frameStamp;
    unsigned char unk_18[8];
    float position[3];
    unsigned char unk_2c[4];
    float low[3];
    unsigned char unk_3c[4];
    float high[3];
};
static_assert(offsetof(SkidClan, next) == 0x00);
static_assert(offsetof(SkidClan, previous) == 0x04);
static_assert(offsetof(SkidClan, firstSetNode) == 0x08);
static_assert(offsetof(SkidClan, lastSetNode) == 0x0c);
static_assert(offsetof(SkidClan, gridKey) == 0x10);
static_assert(offsetof(SkidClan, frameStamp) == 0x14);
static_assert(offsetof(SkidClan, position) == 0x20);
static_assert(offsetof(SkidClan, low) == 0x30);
static_assert(offsetof(SkidClan, high) == 0x40);

}  // namespace nfs::world
