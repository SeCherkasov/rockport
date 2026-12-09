#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

// The native mixer snapshot covers a span of live sound state, not an
// independent payload buffer. The two named views share this storage.
struct MixMapPublicationStorage {
    copy::Bss_009142A4 header;
    copy::Bss_009142AC defaultEntries;
    copy::Bss_009142B4 mode;
    copy::Bss_009142BC unk_18;
    copy::Bss_009142C8 markerDelays;
    NfsPtr bankSlots[2];
    float elapsedSeconds;
    copy::Bss_009142DC updateClock;
    copy::Group_009142E4 flags;
    copy::Bss_009142EC unk_48;
    uint32_t turboCount;
    copy::Bss_009142F4 turboState;
    copy::Bss_00914318 unk_74;
    copy::Bss_00914324 lastHornTime;

    static constexpr unsigned kSnapshotOffset = sizeof(NfsPtr);
    static constexpr unsigned kSnapshotWordCount = 0x20;
};

static_assert(alignof(MixMapPublicationStorage) == 4);
static_assert(sizeof(MixMapPublicationStorage) == 0x88);
static_assert(offsetof(MixMapPublicationStorage, header) == 0x00);
static_assert(offsetof(MixMapPublicationStorage, defaultEntries) == 0x08);
static_assert(offsetof(MixMapPublicationStorage, mode) == 0x10);
static_assert(offsetof(MixMapPublicationStorage, unk_18) == 0x18);
static_assert(offsetof(MixMapPublicationStorage, markerDelays) == 0x24);
static_assert(offsetof(MixMapPublicationStorage, bankSlots) == 0x2c);
static_assert(offsetof(MixMapPublicationStorage, elapsedSeconds) == 0x34);
static_assert(offsetof(MixMapPublicationStorage, updateClock) == 0x38);
static_assert(offsetof(MixMapPublicationStorage, flags) == 0x40);
static_assert(offsetof(MixMapPublicationStorage, unk_48) == 0x48);
static_assert(offsetof(MixMapPublicationStorage, turboCount) == 0x4c);
static_assert(offsetof(MixMapPublicationStorage, turboState) == 0x50);
static_assert(offsetof(MixMapPublicationStorage, unk_74) == 0x74);
static_assert(offsetof(MixMapPublicationStorage, lastHornTime) == 0x80);
static_assert(MixMapPublicationStorage::kSnapshotOffset == 4);
static_assert(MixMapPublicationStorage::kSnapshotOffset +
              MixMapPublicationStorage::kSnapshotWordCount * sizeof(uint32_t) == 0x84);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MixMapPublicationStorage mixMapPublicationStorage __asm__("mixMapPublicationStorage");
#endif

inline const volatile MixMapPublicationStorage& MixMapPublication() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return mixMapPublicationStorage;
#else
    return *reinterpret_cast<const volatile MixMapPublicationStorage*>(NFS_AT(bss_009142A4));
#endif
}

}  // namespace nfs::audio
