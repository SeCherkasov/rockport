#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/online_track_view_screen.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/race/database/race_database.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);

void OnlineTrackViewScreen::BindTrackMap() {
    auto* const fields = static_cast<volatile OnlineTrackViewScreen*>(this);
    const char* const titlePackage = fields->base.base.packageName;
    language::SetObjectTextKey(const_cast<char*>(titlePackage), 0x42adb44cu, 0x3bc6066du);
    // Native557228 holds the post-caption package across HashFormatted.
    const char* const packageName = fields->base.base.packageName;
    const unsigned key = str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B148)));
    void* widget = nullptr;
    if (packageName != nullptr) {
        void* const manager = *reinterpret_cast<void* const volatile*>(NFS_AT(publishedFrontendController));
        void* const package = LookupName(manager, packageName);
        if (package != nullptr) widget = FindByMatcher(package, reinterpret_cast<const void*>(key));
    }
    fields->base.mapWidget = widget;
}

race::RaceParameters* OnlineTrackViewScreen::FindSelectedRace() {
    const auto* const settings = *reinterpret_cast<unsigned char* const volatile*>(NFS_AT(bss_0091CF90));
    const unsigned eventHash = *reinterpret_cast<const volatile unsigned*>(settings + 0x18c);
    // Keep the database read after the event hash, as in native54BBC3..54BBCA.
    auto* const database = *reinterpret_cast<race::RaceDatabase* const volatile*>(::nfs::race::PublishedRaceDatabase::Address());
    return database->FindByEventHash(eventHash);
}

void OnlineTrackViewScreen::LinkSelectedRace(race::RaceParameters* race) {
    auto* row = static_cast<TrackSelectionRow*>(memory::runtime::Allocate(sizeof(TrackSelectionRow)));
    if (row != nullptr) {
        auto* const fields = static_cast<volatile TrackSelectionRow*>(row);
        fields->race = race;
        fields->locked = 1;
        fields->group = 0;
    }
    // The accepted base ring policy also links a refused allocation. Retain
    // native54BBF5..54BC02 instead of adding a successful empty-list path.
    row = Opaque(row);
    auto* const fields = static_cast<volatile OnlineTrackViewScreen*>(this);
    auto* const tail = fields->base.tracks.last;
    auto* const head = reinterpret_cast<TrackSelectionRow*>(&base.tracks);
    static_cast<volatile TrackSelectionRow*>(tail)->next = row;
    fields->base.tracks.last = row;
    static_cast<volatile TrackSelectionRow*>(row)->previous = tail;
    static_cast<volatile TrackSelectionRow*>(row)->next = head;
}

void OnlineTrackViewScreen::PublishSelectedRace() {
    auto* const fields = static_cast<volatile OnlineTrackViewScreen*>(this);
    auto* const first = fields->base.tracks.first;
    fields->base.selected = first;
    race::RaceParameters* const race = static_cast<volatile TrackSelectionRow*>(first)->race;
    fields->base.selectedRace = race;
    // Same accepted notification packet as TrackSelectionScreen::AcceptTrack.
    CodeAt<void NFS_THISCALL(void*, void*)>(0x007a30c0u)(this, race);
}

// Whole54BB90..54BC20,145bytes: thiscall0/formalvoid/bareRET; no own EH/x87.
void NFS_THISCALL OnlineTrackViewScreen::RefillTracks(OnlineTrackViewScreen* self) {
    self->base.ClearTracks();
    race::RaceParameters* const race = self->FindSelectedRace();
    self->LinkSelectedRace(race);
    self->PublishSelectedRace();
}

// Whole557210..557272,99bytes: thiscall0/formalvoid; final base publication.
// Private saved homes/frame positions and caller-saved residues are not contracts.
void NFS_THISCALL OnlineTrackViewScreen::Refresh(OnlineTrackViewScreen* self) {
    self->BindTrackMap();
    RefillTracks(self);
    self->base.PublishFields();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00557210, nfs::frontend::OnlineTrackViewScreen::Refresh);
NFS_DIAGNOSTIC_CODE(0x00557210, nfs::frontend::OnlineTrackViewScreen::Refresh);
NFS_BIND_CODE(0x0054bb90, nfs::frontend::OnlineTrackViewScreen::RefillTracks);
NFS_DIAGNOSTIC_CODE(0x0054bb90, nfs::frontend::OnlineTrackViewScreen::RefillTracks);
