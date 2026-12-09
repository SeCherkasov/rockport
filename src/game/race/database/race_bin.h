#pragma once

#include "game/attrib/collections/collection_handle.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::attrib { class GameplayVault; }

namespace nfs::race {
// The final word is serialized intact, although progress refresh writes its
// two counters separately. Construction owns only the embedded handle.
struct __attribute__((may_alias)) RaceBin {
    attrib::CollectionHandle attributes;
    attrib::GameplayVault* vault;
    unsigned short matched;
    unsigned short enabled;

    RaceBin* Initialize(unsigned collectionKey);
    void RegisterVaultWithoutImage();
    unsigned BaselineUnlockCount();
    unsigned BaselineUnlockKey(unsigned index);
    void RefreshProgress();
    unsigned EventHash(unsigned listKey, unsigned index);
    const char* Name(unsigned index);
    unsigned StoreProgress(unsigned* output) const;
    unsigned LoadProgress(const unsigned* input);

private:
    const unsigned* ValueOrDefault(unsigned key, unsigned index);
};
static_assert(sizeof(RaceBin) == 0x1c);
static_assert(offsetof(RaceBin, attributes) == 0);
static_assert(offsetof(RaceBin, vault) == 0x14);
static_assert(offsetof(RaceBin, matched) == 0x18);
static_assert(offsetof(RaceBin, enabled) == 0x1a);
unsigned NFS_THISCALL GetCompletedChallenges(const RaceBin*);
unsigned NFS_THISCALL GetAwardedRaceWins(const RaceBin*);

}  // namespace nfs::race
