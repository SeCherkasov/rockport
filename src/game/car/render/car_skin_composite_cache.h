#pragma once

#include <cstddef>

namespace nfs::car {

struct __attribute__((may_alias)) SkinCompositeTexture {
    unsigned char unk_00[0x24];
    volatile unsigned kind;
};

// The twenty-word packet prepared by CompositeSkin. Only the native key
// subset participates in equality; publication and invalidation cover all words.
struct __attribute__((may_alias)) SkinCompositeRecord {
    const SkinCompositeTexture* volatile texture;
    volatile unsigned tintWords[5];
    volatile unsigned layerWords[13];
    volatile unsigned layerCount;
};
static_assert(offsetof(SkinCompositeTexture, kind) == 0x24);
static_assert(offsetof(SkinCompositeRecord, tintWords) == 0x04);
static_assert(offsetof(SkinCompositeRecord, layerWords) == 0x18);
static_assert(offsetof(SkinCompositeRecord, layerCount) == 0x4c);
static_assert(sizeof(SkinCompositeRecord) == 0x50);

class CarSkinCompositeCache {
public:
    static SkinCompositeRecord* Find(unsigned textureKind);
    static bool Equivalent(const SkinCompositeRecord* first,
                           const SkinCompositeRecord* second);
    static int Contains(const SkinCompositeRecord* record);
    static void Store(const SkinCompositeRecord* record);
    static void Invalidate(unsigned textureKind);
    static volatile unsigned& LastLayerCountCell();
};
}  // namespace nfs::car
