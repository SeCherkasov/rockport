#pragma once

#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/profiles/licensed_music_storage.h"

namespace nfs::attrib {

struct __attribute__((may_alias)) LicensedMusicSlot {
    unsigned index;
    unsigned char kind;
    unsigned char unknown_05[3];
};
static_assert(sizeof(LicensedMusicSlot) == 8);

// Owns rebuilding the shared licensed-track table and publishing its kinds
// into a profile. The existing profile cleanup frame calls Unwind, so the
// borrowed packet and active handle credits stay in that same operation.
class LicensedMusicCatalogue {
public:
    explicit LicensedMusicCatalogue(volatile unsigned* arguments)
        : arguments_(arguments) {}

    void Rebuild();
    void PublishKinds(LicensedMusicSlot* slots) const;
    static void RebuildEntryMasks(int force);
    void Unwind();

private:
    friend struct CatalogueStorageEntries;
    using Track = LicensedTrack;
    using Storage = detail::LicensedMusicStorage;

    static volatile Storage& SharedStorage();
    static volatile int& Count();
    static Track** ReleaseTracks();
    static void PrepareStorage();
    bool BindMusic();
    Track* BeginTrack();
    void ReadTrack(Track* record, int slot);
    void AppendTrack(Track* record);

    volatile unsigned* arguments_;
    volatile int credit_ = -1;
    CollectionHandle music_;
    CollectionHandle referenced_;
};
static_assert(sizeof(LicensedMusicCatalogue) == 0x30);

}  // namespace nfs::attrib
