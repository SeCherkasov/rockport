#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/flow/content_mode.h"
#include "game/frontend/screens/track_selection_detail.h"
#include "core/opaque.h"

namespace nfs::frontend {
using namespace track_selection_detail;
namespace {
int TrackMode() {
    void* const config = Config();
    if ((At<unsigned char>(config, 0x12c) & 1u) != 0)
        return 2;
    const unsigned flags = At<unsigned>(config, 0x12c);
    if ((flags & 4u) != 0)
        return 1;
    return (flags & 0x48u) != 0 ? 4 : 0;
}
}
void TrackSelectionScreen::ClearTracks() {
    auto* const head = reinterpret_cast<TrackSelectionRow*>(&tracks);
    auto* node = View(this)->tracks.first;
    while (node != head) {
        auto* const next = At<TrackSelectionRow*>(node, 0);
        auto* const previous = At<TrackSelectionRow*>(node, 4);
        At<TrackSelectionRow*>(previous, 0) = next;
        At<TrackSelectionRow*>(next, 4) = previous;
        memory::runtime::Release(node);
        node = View(this)->tracks.first;
    }
}
void TrackSelectionScreen::LinkTrack(::nfs::race::RaceParameters* race,
                                    unsigned char locked,
                                    const volatile int& group) {
    auto* node = static_cast<TrackSelectionRow*>(memory::runtime::Allocate(sizeof(TrackSelectionRow)));
    if (node != nullptr) {
        const int actualGroup = group;
        At<::nfs::race::RaceParameters*>(node, 8) = race;
        At<unsigned char>(node, 0xc) = locked;
        At<int>(node, 0x10) = actualGroup;
    }
    // Native also links a refused allocation. Keep that established failure
    // behavior rather than adding a successful empty-list path.
    node = Opaque(node);
    auto* const tail = View(this)->tracks.last;
    auto* const head = reinterpret_cast<TrackSelectionRow*>(&tracks);
    At<TrackSelectionRow*>(tail, 0) = node;
    View(this)->tracks.last = node;
    At<TrackSelectionRow*>(node, 4) = tail;
    At<TrackSelectionRow*>(node, 0) = head;
}
void TrackSelectionScreen::TryAddTrack(::nfs::race::RaceParameters* race,
                                      const volatile int& mode,
                                      const volatile int& group) {
    const unsigned firstKey = race->EventHash();
    if (CodeAt<unsigned char(unsigned)>(0x00576a20u)(firstKey) == 0)
        return;
    if (static_cast<unsigned char>(race->ReadFlag(0xa4e6fcfdu, 14)) != 0)
        return;
    const int raceType = static_cast<int>(race->RaceType());
    if (raceType != At<int>(Config(), 0x18))
        return;
    if (static_cast<unsigned char>(race->ReadFlag(0x8cb01abfu, 4)) != 0)
        return;

    if (::nfs::frontend::ContentMode::Current() != 0) {
        if (CodeAt<unsigned char NFS_THISCALL(void*, void*)>(0x007a3140u)(this, race) == 0)
            return;
        LinkTrack(race, 0, group);
        return;
    }
    void* const record = RecordAt_56dbe0(Config(), 0xb);
    const unsigned char wanted = At<unsigned char>(record, 0xd);
    const int region = static_cast<int>(race->RegionIndex());
    if (region != wanted && wanted != 3)
        return;

    const unsigned key = race->EventHash();
    const int actualMode = mode; // Native reads original S+8 after EventHash.
    const unsigned char allowed = CodeAt<unsigned char(int, unsigned, int)>(0x00576790u)(
        actualMode, key, 0);
    LinkTrack(race, allowed == 0 ? 1 : 0, group);

    const unsigned flags = At<unsigned>(Config(), 0x12c);
    unsigned chosen = 0;
    if ((flags & 0x48u) == 0)
        chosen = At<unsigned>(RecordAt_56dbe0(Config(), 0xb), 0);
    if (race->EventHash() == chosen)
        View(this)->selected = View(this)->tracks.last;
}
void TrackSelectionScreen::RebuildTracks() {
    ClearTracks();
    const int mode = TrackMode();
    View(this)->selected = nullptr;
    int group = 0x15;
    do {
        auto* const bag = World()->FindBin(group);
        unsigned index = 0;
        while (index < CodeAt<unsigned NFS_THISCALL(void*)>(0x005dcf70u)(bag)) {
            void* const item = CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00601060u)(bag, index);
            auto* const race = World()->FindByEventHash(reinterpret_cast<unsigned>(item));
            TryAddTrack(race, mode, group);
            ++index;
        }
        index = 0;
        while (index < CodeAt<unsigned NFS_THISCALL(void*)>(0x005dcf60u)(bag)) {
            void* const item = CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00601020u)(bag, index);
            auto* const race = World()->FindByEventHash(reinterpret_cast<unsigned>(item));
            TryAddTrack(race, mode, group);
            ++index;
        }
        if (group == 0x15)
            group = 0x10;
        --group;
    } while (group > 0);

    if (View(this)->selected == nullptr) {
        View(this)->selectedRace = nullptr;
        if (stl::RingPositionOf(&tracks, nullptr) > 0)
            View(this)->selected = View(this)->tracks.first;
    }
    auto* const picked = View(this)->selected;
    if (picked != nullptr)
        View(this)->selectedRace = At<::nfs::race::RaceParameters*>(picked, 8);
    // This tail reads the race before the widget (the step tail does the
    // reverse); both values are held across the map publication.
    auto* const race = View(this)->selectedRace;
    void* const widget = View(this)->mapWidget;
    ::nfs::frontend::UITrackMapStreamer::Attach(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(&map),
        race,
        widget,
        nullptr,
        nullptr);
}
} // namespace nfs::frontend
