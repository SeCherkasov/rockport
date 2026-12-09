#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/career/rap_sheet_race_events_detail.h"
#include <bit>

namespace nfs::frontend {
using namespace race_events_detail;
void RapSheetRaceEventsScreen::RefreshHeader() {
    events.Refresh();
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    void* selected = fields.events.selected;
    const char* package = fields.base.packageName;
    const unsigned position = Count(&events.data, selected == nullptr ? nullptr : Field(selected, 4));
    FormatPackageText(const_cast<char*>(package), 0x5a856a34u, Text(NFS_AT(rdata_0089D748, 0x1c)), position);
    package = fields.base.packageName;
    const unsigned count = Count(&events.data);
    FormatPackageText(const_cast<char*>(package), 0x2d4d22c8u, Text(NFS_AT(rdata_0089D748, 0x1c)), count);
    void* profile = Profile();
    package = fields.base.packageName;
    const unsigned bounty = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(Field(profile, 0x414))));
    const char* label = Localized(0xce6b99b1u);
    FormatPackageText(const_cast<char*>(package), 0xb514e2d8u, Text(NFS_AT(rdata_0089D6E8)), label, bounty);
    profile = Profile();
    const unsigned heat = At<unsigned>(profile, 0xb4);
    package = fields.base.packageName;
    label = Localized(0x073b79e0u);
    FormatPackageText(const_cast<char*>(package), 0xf91a59f6u, Text(NFS_AT(rdata_0089D6E8)), label, heat);

    selected = fields.events.selected;
    void* const world = World();
    const unsigned ordinal = Count(&events.data, selected == nullptr ? nullptr : Field(selected, 4)) - 1u;
    const unsigned kind = attrib::ReadListedWord_5e47c0(world, ordinal);
    void* const registry = Global<void*>(NFS_AT(bss_0091CF90));
    package = fields.base.packageName;
    const unsigned picture = Pick_56de70(registry, kind);
    void* const widget = FindWidgetIn(package, 0xf97ec5d5u);
    if (widget != nullptr && At<unsigned>(widget, 0x18) == 1 && At<unsigned>(widget, 0x24) != picture) {
        const unsigned flags = At<unsigned>(widget, 0x1c) | 0x2400000u;
        At<unsigned>(widget, 0x24) = picture;
        At<unsigned>(widget, 0x1c) = flags;
    }
    selected = fields.events.selected;
    if (selected == nullptr) return;
    const bool unavailable = At<unsigned char>(selected, 0x16) != 0;
    package = fields.base.packageName;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()),
        Pointer(unavailable ? 0xc5dd9d68u : 0x38091fa1u), package, -4, 0xff);
    selected = fields.events.selected;
    package = fields.base.packageName;
    const unsigned nameOrdinal = Count(&events.data, selected == nullptr ? nullptr : Field(selected, 4));
    const unsigned name =
        shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10CC)>(nameOrdinal);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), 0x028049d6u, name);
    PublishVisibleIcons();
}
void RapSheetRaceEventsScreen::PublishVisibleIcons() {
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    unsigned index = 0;
    while (std::bit_cast<int>(index) < std::bit_cast<int>(Count(&events.rows))) {
        RaceEventRow* const row = RowAt(static_cast<unsigned>(fields.events.firstVisible) + index);
        ++index;
        const unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D8A4)), index);
        void* const widget = FindWidget(key);
        if (widget != nullptr && At<unsigned>(widget, 0x18) == 1 && At<unsigned>(widget, 0x24) != 0x18ed48u) {
            At<unsigned>(widget, 0x24) = 0x18ed48u;
            At<unsigned>(widget, 0x1c) |= 0x2400000u;
        }
        if (row != nullptr) MarkSubtree(FindWidget(key));
    }
}
}  // namespace nfs::frontend
