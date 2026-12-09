#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::render {

struct TextureAnimationStorage;
struct TextureAnimationTextureRegistry;
struct __attribute__((may_alias)) TextureAnimationTarget {
    TextureAnimationStorage* volatile storage;
};
struct __attribute__((may_alias)) TextureAnimationData {
    unsigned volatile textureWord;
};
struct __attribute__((may_alias)) TextureAnimationFrame {
    unsigned volatile key;
    TextureAnimationTarget* volatile target;
    TextureAnimationData* volatile data;
    unsigned unk_0c;
};
struct __attribute__((may_alias)) TextureAnimationRecord {
    unsigned char unk_00[0x18];
    unsigned volatile key;
    int volatile frameCount;
    int volatile stepCount;
    int volatile clock;
    TextureAnimationFrame* volatile frames;
    unsigned volatile playing;
    int volatile shownFrame;
};
struct __attribute__((may_alias)) TextureAnimationPackState {
    TextureAnimationPackState* volatile next;
    TextureAnimationPackState* volatile previous;
    TextureAnimationTextureRegistry* volatile textures;
    TextureAnimationRecord* volatile records;
    TextureAnimationFrame* volatile frames;
    int volatile recordCount;
    unsigned volatile frameCount;
};
static_assert(sizeof(TextureAnimationFrame) == 0x10);
static_assert(offsetof(TextureAnimationFrame, key) == 0);
static_assert(offsetof(TextureAnimationFrame, target) == 4);
static_assert(offsetof(TextureAnimationFrame, data) == 8);
static_assert(sizeof(TextureAnimationRecord) == 0x34);
static_assert(offsetof(TextureAnimationRecord, key) == 0x18);
static_assert(offsetof(TextureAnimationRecord, frameCount) == 0x1c);
static_assert(offsetof(TextureAnimationRecord, stepCount) == 0x20);
static_assert(offsetof(TextureAnimationRecord, clock) == 0x24);
static_assert(offsetof(TextureAnimationRecord, frames) == 0x28);
static_assert(offsetof(TextureAnimationRecord, playing) == 0x2c);
static_assert(offsetof(TextureAnimationRecord, shownFrame) == 0x30);
static_assert(offsetof(TextureAnimationPackState, textures) == 0x08);
static_assert(offsetof(TextureAnimationPackState, records) == 0x0c);
static_assert(offsetof(TextureAnimationPackState, frames) == 0x10);
static_assert(offsetof(TextureAnimationPackState, recordCount) == 0x14);
static_assert(offsetof(TextureAnimationPackState, frameCount) == 0x18);

class TextureAnimations final {
public:
    static TextureAnimationPackState* NFS_THISCALL ConstructPack(
        TextureAnimationPackState* pack, TextureAnimationTextureRegistry* textures,
        TextureAnimationRecord* records, TextureAnimationFrame* frames,
        int recordCount, unsigned frameCount);
    // The loader passes null after allocation failure; native initialization
    // still reads the pack, so this operation deliberately has no null guard.
    static void InitializePack(TextureAnimationPackState* pack);
    static TextureAnimationRecord* FindRecordByKey(unsigned key);
    static void Update();
    static void DestroyPack(TextureAnimationPackState& pack);
    static TextureAnimationData* CreateData(TextureAnimationTarget& target);
    static void ReleaseData(TextureAnimationData* data);
    static void SetData(TextureAnimationTarget* target, const TextureAnimationData* data);

private:
    static void InitializeRecord(TextureAnimationPackState& pack,
                                 TextureAnimationRecord& record);
    static void UpdateRecord(TextureAnimationRecord& record,
                             const volatile float& gameClock,
                             const volatile float& realClock);
};

}  // namespace nfs::render
