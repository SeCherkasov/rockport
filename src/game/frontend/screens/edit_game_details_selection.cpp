#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/edit_game_details.h"

#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include <bit>

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
}
namespace nfs::str {
char* Copy(char*, const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::frontend {
namespace {
void* Profile() { return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)); }
volatile unsigned char& ProfileFlag(void* profile) {
    return *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned>(Opaque(profile)) + 0x141u);
}
int Direction(const int& forward) { return static_cast<const volatile int&>(forward); }
}
void* EditGameDetails::DatumAt(int index) {
    using RingAt = OptionRowLink* NFS_THISCALL(void*, int);
    OptionRowLink* link = CodeAt<RingAt>(0x0045d380u)(&options.rows, index);
    void* row = link != nullptr ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
    return options.DatumForRow(row);
}
char* EditGameDetails::ColumnText(void* datum) {
    auto* value = static_cast<volatile OptionTextDatum*>(Opaque(datum));
    OptionRowLink* column = value->columns.next;
    unsigned base = column != nullptr ? reinterpret_cast<unsigned>(column) - 4u : 0;
    return reinterpret_cast<char*>(Opaque(base) + 0xcu);
}
char* EditGameDetails::DatumText(void* datum) {
    // 51DD80 is a separate native text accessor, also used by null datums.
    using Text = char* NFS_THISCALL(void*);
    return CodeAt<Text>(0x0051dd80u)(datum);
}
void EditGameDetails::ApplySelectedMode() {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    auto* descriptor = static_cast<volatile RaceModeChoice*>(Opaque(fields->mode));
    switch (descriptor->kind) {
        case 0: fields->selectedTrack = fields->sprint; break;
        case 1:
            fields->selectedTrack = fields->circuit;
            if (ProfileFlag(Profile()) != 0) fields->laps = 3;
            break;
        case 2: fields->selectedTrack = fields->drag; break;
    }
    const char* const package = fields->base.packageName;
    const unsigned tag = descriptor->widgetTag;
    if (package != nullptr) {
        void* owner = LookupName(CurrentOptionScreenStack(), package);
        if (owner != nullptr) {
            auto* widget = static_cast<RaceModeWidget*>(FindByMatcher(owner, reinterpret_cast<const void*>(0xceb82625u)));
            if (widget != nullptr) {
                auto* record = static_cast<volatile RaceModeWidget*>(widget);
                if (record->kind == 1 && record->tag != tag) {
                    const unsigned flags = record->flags | 0x02400000u;
                    record->tag = tag;
                    record->flags = flags;
                }
            }
        }
    }
    void* datum = fields->options.selectedDatum;
    // Column selection precedes localization, while the descriptor is reloaded.
    auto* columns = static_cast<volatile OptionTextDatum*>(Opaque(datum));
    OptionRowLink* column = columns->columns.next;
    unsigned base = column != nullptr ? reinterpret_cast<unsigned>(column) - 4u : 0;
    const unsigned key = static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->nameKey;
    const char* name = ::nfs::frontend::language::LookupText(key);
    str::Copy(reinterpret_cast<char*>(Opaque(base) + 0xcu), name);
    PublishTrackDetails();
}
void EditGameDetails::PublishCount(unsigned& count, int index, char* text) {
    void* datum = DatumAt(index);
    const unsigned value = static_cast<volatile unsigned&>(count);
    str::FormatIgnoringSize(text, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), std::bit_cast<int>(value));
    str::Copy(ColumnText(datum), text);
}
void EditGameDetails::ToggleFlag(unsigned char& flag, int index) {
    auto& cell = static_cast<volatile unsigned char&>(flag);
    cell = static_cast<unsigned char>(cell == 0);
    void* datum = DatumAt(index);
    const unsigned key = cell != 0 ? 0x417b2604u : 0x70dfe5c2u;
    const char* text = ::nfs::frontend::language::LookupText(key);
    char* destination = DatumText(datum);
    str::Copy(destination, text);
}
void EditGameDetails::StepSelectedOption(const int& forward) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    char text[0x20];
    ZeroWordsBlock(text, 8);
    const unsigned slot = options.IndexOfDatum(fields->options.selectedDatum) - 1u;
    switch (slot) {
        case 0: {
            const bool advance = Direction(forward) != 0;
            OptionRowLink* standing = LinkOf(fields->mode);
            using Walk = RaceModeChoice* NFS_THISCALL(void*, OptionRowLink*);
            fields->mode = advance ? CodeAt<Walk>(0x00519d30u)(&modes, standing)
                                   : CodeAt<Walk>(0x00519d50u)(&modes, standing);
            ApplySelectedMode();
            break;
        }
        case 1: {
            const bool advance = Direction(forward) != 0;
            const unsigned kind = static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->kind;
            OptionRowLink* head = nullptr;
            switch (kind) {
                case 0: head = &sprints; break;
                case 1: head = &circuits; break;
                case 2: head = &drags; break;
            }
            if (head != nullptr) {
                fields->selectedTrack = reinterpret_cast<RaceTrackChoice*>(StepLink(
                    reinterpret_cast<OptionRowLink*>(fields->selectedTrack), head, advance));
            }
            PublishTrackDetails();
            break;
        }
        case 2: {
            const bool advance = Direction(forward) != 0;
            const unsigned stepped = fields->racers + (advance ? 1u : ~0u);
            fields->racers = stepped;
            if (advance) {
                const unsigned maximum = *reinterpret_cast<volatile unsigned char*>(NFS_AT(lobbySharedLimits));
                if (std::bit_cast<int>(stepped) > static_cast<int>(maximum)) fields->racers = 2;
            } else if (std::bit_cast<int>(stepped) < 2) {
                fields->racers = *reinterpret_cast<volatile unsigned char*>(NFS_AT(lobbySharedLimits));
            }
            PublishCount(racers, 2, text);
            break;
        }
        case 3: {
            void* const profile = Profile();
            const bool turned = ProfileFlag(profile) == 0;
            ProfileFlag(profile) = static_cast<unsigned char>(turned);
            void* datum = DatumAt(3);
            const char* value = ::nfs::frontend::language::LookupText(turned ? 0x70e01038u : 0x417b25e4u);
            char* destination = DatumText(datum);
            str::Copy(destination, value);
            break;
        }
        case 5: {
            const bool advance = Direction(forward) != 0;
            const unsigned stepped = fields->laps + (advance ? 1u : ~0u);
            fields->laps = stepped;
            if (advance ? std::bit_cast<int>(stepped) > 8 : std::bit_cast<int>(stepped) < 1)
                fields->laps = advance ? 1u : 8u;
            PublishCount(laps, 5, text);
            break;
        }
        case 6: ToggleFlag(traffic, 6); break;
        case 7: ToggleFlag(catchUp, 7); break;
        case 8: ToggleFlag(collision, 8); break;
    }
    options.RefreshLayout(1);
}
}  // namespace nfs::frontend
