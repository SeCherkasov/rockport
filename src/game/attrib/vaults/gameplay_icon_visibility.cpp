#include "game/sim/cinematic_storage.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/icons/world_icon.h"
#include "game/string/string.h"

#include "core/original.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}
namespace nfs::world {
int NFS_THISCALL AlternateNumber_7236e0(void* self, int number);
void* NFS_THISCALL FindByWord8_723650(void* self, unsigned key);
void* NFS_THISCALL TrackPathManager_FindZone(void* self, const float* point,
                                            int kind, void* cursor);
}

namespace nfs::attrib {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Prefix views of records supplied by the existing world providers.
struct __attribute__((may_alias)) SectionNumberView {
    unsigned char unk_00[0xc];
    short number;
};
struct __attribute__((may_alias)) SectionKindView {
    unsigned char unk_00[0xc];
    int kind;
};
struct __attribute__((may_alias)) ZonePointView {
    unsigned unk_00;
    unsigned firstWord;
    unsigned secondWord;
    unsigned char unk_0c[8];
    unsigned thirdWord;
};
struct __attribute__((may_alias)) RaceEventView {
    unsigned char unk_00[0x1968];
    void* event;
};
static_assert(offsetof(SectionNumberView, number) == 0xc);
static_assert(offsetof(SectionKindView, kind) == 0xc);
static_assert(offsetof(ZonePointView, firstWord) == 4);
static_assert(offsetof(ZonePointView, secondWord) == 8);
static_assert(offsetof(ZonePointView, thirdWord) == 0x14);
static_assert(offsetof(RaceEventView, event) == 0x1968);

void FindPendingSection(race::WorldIcon& icon) {
    if (icon.section < 0 &&
        ::nfs::world::VisibleSectionManager::Shared().field_54 != nullptr) {
        // This caller reads x before y, unlike the standalone FindSection entry.
        unsigned point[2];
        point[0] = icon.positionWords[0];
        point[1] = icon.positionWords[1];
        const auto* const region = static_cast<const SectionNumberView*>(
            world::FindVisibleSectionRegion(&::nfs::world::VisibleSectionManager::Shared(),
                                   reinterpret_cast<const float*>(point)));
        if (region != nullptr) {
            const short number = region->number;
            icon.section = number;
            icon.alternate = static_cast<short>(world::AlternateNumber_7236e0(
                &::nfs::world::TrackStreamer::Current(), number));
        }
    }
}

void BroadcastIconMarkers() {
    const unsigned hash = str::Hash(
        ::nfs::attrib::pursuit_stat_names::IconMarker());
    // Preserve the opaque walker/context transport and two-word packet.
    using Broadcast = void(void* callback, unsigned hash);
    ::nfs::CodeAt<Broadcast>(0x00727240u)(reinterpret_cast<void*>(&GameplayManager::CreateMatchingEventIcon), hash);
}

template <void (race::WorldIcon::*Apply)()>
void ApplyToSection(GameplayManager& manager, int wanted) {
    unsigned index = 0;
    while (index < manager.field_2bc) {
        auto* const icon = static_cast<race::WorldIcon*>(manager.field_2c4[index]);
        FindPendingSection(*icon);
        if (icon->section == wanted || icon->alternate == wanted) {
            (icon->*Apply)();
        }
        ++index;
    }
}

}  // namespace

void GameplayManager::ShowSectionIcons(int section, unsigned char spawn) {
    GameplayManager* const manager = Current();
    if (manager == nullptr) {
        return;
    }
    if (spawn != 0) {
        manager->SpawnSectionIcons(section);
    } else {
        manager->UnspawnSectionIcons(section);
    }
}

void GameplayManager::SpawnSectionIcons(int section) {
    ApplyToSection<&race::WorldIcon::Activate>(*this, section);
}

void GameplayManager::UnspawnSectionIcons(int section) {
    ApplyToSection<&race::WorldIcon::Unspawn>(*this, section);
}

void GameplayManager::SpawnLoadedSectionIcons() {
    unsigned index = 0;
    while (index < field_2bc) {
        auto* const icon = static_cast<race::WorldIcon*>(field_2c4[index]);
        FindPendingSection(*icon);
        if (icon->section >= 0) {
            const auto* const own = static_cast<const SectionKindView*>(
                world::FindByWord8_723650(
                    &::nfs::world::TrackStreamer::Current(),
                    static_cast<unsigned>(static_cast<int>(icon->section))));
            bool wake = own != nullptr && own->kind == 4;
            if (!wake) {
                const auto* const other = static_cast<const SectionKindView*>(
                    world::FindByWord8_723650(
                        &::nfs::world::TrackStreamer::Current(),
                        static_cast<unsigned>(static_cast<int>(icon->alternate))));
                wake = other != nullptr && other->kind == 4;
            }
            if (wake) {
                icon->Activate();
            }
        }
        ++index;
    }
}

void GameplayManager::UpdateIconVisibility() {
    field_2ca = field_2ce;
    field_2cb = field_2d0;
    field_2cc = field_2ce;
    unsigned char mode = 0;
    auto* const raceStatus = Global<RaceEventView*>(::nfs::race::PublishedRaceStatus::Address());
    if (raceStatus != nullptr) {
        void* const event = raceStatus->event;
        if (event != nullptr && reinterpret_cast<const race::RaceParameters*>(event)->RaceType() == 5) {
            mode = 1;
        }
    }
    field_2cd = mode;
    const bool overlay = Global<void*>(::nfs::sim::CinematicDirectorAddress()) != nullptr;
    const unsigned char fill = Global<unsigned char>(::nfs::race::AllGameplayIconsAddress()) != 0;
    unsigned char allowed[17];
    for (auto& value : allowed) {
        value = fill;
    }
    if (fill == 0 && !overlay) {
        const unsigned char common = field_2ca;
        for (unsigned kind = 1; kind < 8; ++kind) {
            allowed[kind] = common;
        }
        allowed[8] = field_2cf;
        allowed[9] = field_2cb;
        allowed[10] = field_2cb;
        allowed[11] = field_2c9;
        allowed[12] = field_2c8;
        allowed[13] = field_2cc;
        allowed[14] = mode;
        allowed[15] = 1;
    }

    const unsigned initialCount = field_2bc;
    field_2c0 = 0;
    if (initialCount == 0) {
        return;
    }
    unsigned index = 0;
    do {
        auto* const icon = static_cast<race::WorldIcon*>(field_2c4[index]);
        const unsigned short flags = icon->flags;
        const bool shown = (flags & 8u) != 0;
        if ((flags & 1u) == 0 || allowed[icon->kind] == 0) {
            if (shown) {
                icon->Hide();
            }
        } else {
            if (!shown && (flags & 4u) != 0) {
                icon->Show();
            }
            // Show callbacks can replace the manager's table and partition.
            void** const icons = field_2c4;
            const unsigned split = field_2c0;
            void* const held = icons[index];
            icons[index] = icons[split];
            icons[split] = held;
            ++field_2c0;
        }
        ++index;
    } while (index < field_2bc);
}

// The former 0x005F19C0 relay: refresh only the currently existing manager.
void GameplayManager::RefreshCurrentZoneIcons() {
    auto* const manager = Current();
    if (manager != nullptr) {
        manager->RefreshZoneIcons();
    }
}

void GameplayManager::RefreshZoneIcons() {
    RemoveMatchingIcons(0xbu);
    void* const paths = &::nfs::world::TrackPathManager::Get();
    void* zone = world::TrackPathManager_FindZone(paths, nullptr, 8, nullptr);
    while (zone != nullptr) {
        const auto* const position = static_cast<const ZonePointView*>(zone);
        const unsigned point[3] = {
            position->firstWord, position->secondWord, position->thirdWord};
        race::WorldIcon* const icon = CreateIcon(0xbu, point, 0, 1);
        if (icon != nullptr) {
            *reinterpret_cast<unsigned char*>(&icon->flags) |= 3u;
        }
        zone = world::TrackPathManager_FindZone(paths, nullptr, 8, zone);
    }
    if (field_118 != 0) {
        SpawnLoadedSectionIcons();
    }
}

void GameplayManager::RefreshIcons() {
    RemoveMatchingIcons(0xcu);
    BroadcastIconMarkers();
    if (field_118 != 0) {
        SpawnLoadedSectionIcons();
    }
}

void GameplayManager::RespawnIcons() {
    GameplayManager* const manager = Current();
    if (manager != nullptr) {
        manager->RefreshIcons();
    }
}

}  // namespace nfs::attrib
