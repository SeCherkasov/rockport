#include "game/car/render/car_skin_quantization_storage.h"
#include "game/car/render/car_skin_composite_cache.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using CacheWord = unsigned __attribute__((may_alias));
constexpr unsigned kLastCacheSlot = copy::kCarSkinCacheSlots - 1;
static_assert(copy::kCarSkinCacheOffset + copy::kCarSkinCacheSlots * sizeof(SkinCompositeRecord) ==
              sizeof(copy::CarSkinQuantizationStorage));

SkinCompositeRecord* Records() {
    return reinterpret_cast<SkinCompositeRecord*>(NFS_AT(carSkinQuantizationStorage, copy::kCarSkinCacheOffset));
}

const volatile CacheWord* Words(const SkinCompositeRecord* record) {
    return reinterpret_cast<const volatile CacheWord*>(record);
}
volatile CacheWord* Words(SkinCompositeRecord* record) {
    return reinterpret_cast<volatile CacheWord*>(record);
}

bool EqualWord(const volatile CacheWord* first,
               const volatile CacheWord* second, unsigned index) {
    const unsigned left = first[index];
    const unsigned right = second[index];
    return left == right;
}

void PublishWords(SkinCompositeRecord* destination,
                  const SkinCompositeRecord* source) {
    auto* const output = Words(destination);
    auto* const input = Words(source);
    // Like the native forward REP MOVSD, each source read precedes its store.
    // This deliberately permits overlap; memcpy would impose another contract.
    for (unsigned index = 0; index != 20; ++index) {
        output[index] = input[index];
    }
}
}  // namespace

SkinCompositeRecord* CarSkinCompositeCache::Find(unsigned textureKind) {
    const unsigned index = textureKind + 0xacf47d50u;
    if (index > kLastCacheSlot) {
        return nullptr;
    }
    return Records() + index;
}

volatile unsigned& CarSkinCompositeCache::LastLayerCountCell() {
    return Records()[kLastCacheSlot].layerCount;
}

bool CarSkinCompositeCache::Equivalent(const SkinCompositeRecord* first,
                                       const SkinCompositeRecord* second) {
    const auto* const left = Words(first);
    const auto* const right = Words(second);
    // The first word is read from the second record first in the native entry.
    const unsigned secondTexture = right[0];
    const unsigned firstTexture = left[0];
    if (firstTexture != secondTexture || !EqualWord(left, right, 1)) {
        return false;
    }
    for (unsigned index = 2; index != 6; ++index) {
        if (!EqualWord(left, right, index)) {
            return false;
        }
    }
    // Words 9..12 and the final count word are not part of the cache key.
    return EqualWord(left, right, 6) && EqualWord(left, right, 7) &&
           EqualWord(left, right, 8) && EqualWord(left, right, 13) &&
           EqualWord(left, right, 14) && EqualWord(left, right, 15) &&
           EqualWord(left, right, 16) && EqualWord(left, right, 17) &&
           EqualWord(left, right, 18);
}

int CarSkinCompositeCache::Contains(const SkinCompositeRecord* record) {
    auto* const slot = Find(record->texture->kind);
    return slot != nullptr && Equivalent(slot, record) ? 1 : 0;
}

void CarSkinCompositeCache::Store(const SkinCompositeRecord* record) {
    auto* const slot = Find(record->texture->kind);
    if (slot != nullptr) {
        PublishWords(slot, record);
    }
}

void CarSkinCompositeCache::Invalidate(unsigned textureKind) {
    auto* const slot = Find(textureKind);
    if (slot != nullptr) {
        auto* const output = Words(slot);
        for (unsigned index = 0; index != 20; ++index) {
            output[index] = 0;
        }
    }
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0073ab50, nfs::car::CarSkinCompositeCache::Find);
NFS_DIAGNOSTIC_CODE(0x0073ab50, nfs::car::CarSkinCompositeCache::Find);
NFS_BIND_CODE(0x0073ab90, nfs::car::CarSkinCompositeCache::Equivalent);
NFS_DIAGNOSTIC_CODE(0x0073ab90, nfs::car::CarSkinCompositeCache::Equivalent);
NFS_BIND_CODE(0x0073ac30, nfs::car::CarSkinCompositeCache::Contains);
NFS_DIAGNOSTIC_CODE(0x0073ac30, nfs::car::CarSkinCompositeCache::Contains);
NFS_BIND_CODE(0x0073acb0, nfs::car::CarSkinCompositeCache::Store);
NFS_DIAGNOSTIC_CODE(0x0073acb0, nfs::car::CarSkinCompositeCache::Store);
NFS_BIND_CODE(0x0073ad20, nfs::car::CarSkinCompositeCache::Invalidate);
NFS_DIAGNOSTIC_CODE(0x0073ad20, nfs::car::CarSkinCompositeCache::Invalidate);
