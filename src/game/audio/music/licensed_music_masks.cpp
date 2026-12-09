#include "game/attrib/profiles/licensed_music_catalogue.h"
#include "game/attrib/profiles/licensed_track_count.h"
#include "game/audio/music/music_request_storage.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void ClearEntryMasks() {
    auto& [along, across] = audio::MusicRequests().slots;
    along.requestWord = 0;
    across.requestWord = 0;
    along.activeCount = 0;
    across.activeCount = 0;
}

void AccumulateEntryMasks(LicensedMusicSlot* entries, int count,
                          unsigned& along, unsigned& across) {
    auto& [alongSlot, acrossSlot] = audio::MusicRequests().slots;
    for (int index = 0; index < count; ++index) {
        const unsigned char kind = entries[index].kind;
        const unsigned shift = entries[index].index;
        if (kind == 1) {
            along |= 1u << (shift & 31);
            ++alongSlot.activeCount;
            alongSlot.requestWord = along;
        } else if (kind == 2) {
            across |= 1u << (shift & 31);
            acrossSlot.requestWord = across;
            ++acrossSlot.activeCount;
        } else if (kind == 3) {
            const unsigned bit = 1u << (shift & 31);
            along |= bit;
            across |= bit;
            ++alongSlot.activeCount;
            acrossSlot.requestWord = across;
            ++acrossSlot.activeCount;
            alongSlot.requestWord = along;
        }
    }
}

void PublishEntryMasks(unsigned along, unsigned across, int force) {
    auto& [alongSlot, acrossSlot] = audio::MusicRequests().slots;
    acrossSlot.pendingMask = across;
    alongSlot.pendingMask = along;
    if (static_cast<unsigned char>(force) != 0) {
        alongSlot.previousIndex = ~0u;
        acrossSlot.previousIndex = ~0u;
    }
}
} // namespace

// 0x004DF330: rebuild the masks of the same profile slots PublishKinds fills.
void LicensedMusicCatalogue::RebuildEntryMasks(int force) {
    auto& [alongSlot, acrossSlot] = audio::MusicRequests().slots;
    void* owner = NFS_OBJ(bss_0091CF90, .field_00);
    alongSlot.randomized = At<unsigned>(At<void*>(owner, 0x10), 0x7c);
    const int count = Global<int>(::nfs::attrib::LicensedTrackCountAddress());
    acrossSlot.randomized = At<unsigned>(At<void*>(owner, 0x10), 0x7c);

    unsigned along = 0;
    unsigned across = 0;
    ClearEntryMasks();
    auto* entries = reinterpret_cast<LicensedMusicSlot*>(
        static_cast<unsigned char*>(At<void*>(owner, 0x10)) + 0x324);
    AccumulateEntryMasks(entries, count, along, across);
    PublishEntryMasks(along, across, force);
}
} // namespace nfs::attrib

NFS_BIND_CODE(0x004df330, nfs::attrib::LicensedMusicCatalogue::RebuildEntryMasks);
NFS_DIAGNOSTIC_CODE(0x004df330, nfs::attrib::LicensedMusicCatalogue::RebuildEntryMasks);
