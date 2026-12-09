#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/interface_index_storage.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/map/map_icon_categories.h"
#include "game/frontend/map/world_map_detail.h"

namespace nfs::frontend {
namespace {
extern const char emptyFormat[] __asm__("sharedZeroSentinel");
extern const char sprintFormat[] __asm__("rdata_008A0280");
extern const char circuitFormat[] __asm__("rdata_008A026C");
extern const char dragFormat[] __asm__("rdata_008A025C");
extern const char knockoutFormat[] __asm__("rdata_008A0248");
extern const char tollboothFormat[] __asm__("rdata_008A0234");
extern const char speedtrapFormat[] __asm__("rdata_008A0220");
extern const char rivalEventFormat[] __asm__("rdata_008A0204");
extern const char safehouseFormat[] __asm__("rdata_008A01EC");
extern const char carLotFormat[] __asm__("rdata_008A01E0");
extern const char shopFormat[] __asm__("rdata_008A01D8");
extern const char hidingSpotFormat[] __asm__("rdata_008A01C8");
extern const char pursuitBreakerFormat[] __asm__("rdata_008A01B4");
extern const char speedtrapCameraFormat[] __asm__("rdata_008A01A0");
extern const char speedtrapRaceCameraFormat[] __asm__("rdata_008A0188");
extern const char checkpointFormat[] __asm__("rdata_008A0174");

constinit MapIconCategory mapIconCategories[MapIconCategories::Count] = {
    {0u, 0x00000000u, emptyFormat, 0x00000000u, 0x00000000u},
    {1u, 0x00000100u, sprintFormat, 0xb94fd70eu, 0x2521e5ebu},
    {2u, 0x00000080u, circuitFormat, 0x034fa2c1u, 0xe9638d3eu},
    {3u, 0x00000400u, dragFormat, 0x6f547e4cu, 0xaaab31e9u},
    {4u, 0x00000200u, knockoutFormat, 0x4930f5fcu, 0x3a015595u},
    {5u, 0x00001000u, tollboothFormat, 0xa15e4505u, 0x1a091045u},
    {6u, 0x00000800u, speedtrapFormat, 0xee7386eau, 0x66c9a7b6u},
    {7u, 0x00008000u, rivalEventFormat, 0x213cc8d1u, 0x9f562d57u},
    {8u, 0x00200000u, safehouseFormat, 0xded7b298u, 0x0ed39f69u},
    {9u, 0x00800000u, carLotFormat, 0xb9d71959u, 0x4eaee18bu},
    {10u, 0x00400000u, shopFormat, 0xe0c8090fu, 0x0cf07089u},
    {11u, 0x02000000u, hidingSpotFormat, 0xa31e817au, 0xf172b456u},
    {12u, 0x04000000u, pursuitBreakerFormat, 0xdac9d619u, 0xd01a771eu},
    {13u, 0x00100000u, speedtrapCameraFormat, 0x5bdcf050u, 0x66c9a7b6u},
    {14u, 0x00100000u, speedtrapRaceCameraFormat, 0xee7386eau, 0x66c9a7b6u},
    {15u, 0x01000000u, checkpointFormat, 0x00000000u, 0x00000000u},
    {16u, 0x00000000u, emptyFormat, 0x00000000u, 0x00000000u},
};

void* FindCollection(const char* name, unsigned key) {
    if (name == nullptr) return nullptr;
    void* const package = LookupName(*reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)), name);
    if (package == nullptr) return nullptr;
    return FindByMatcher(package, reinterpret_cast<const void*>(key));
}
}

MapIconCategory volatile* MapIconCategories::Rows() {
    return mapIconCategories;
}

MapIconCategory volatile& MapIconCategories::FindByMask(unsigned mask) {
    auto* const rows = Rows();
    for (unsigned kind = 0; kind != Count; ++kind) {
        if (rows[kind].visibilityMask == mask) {
            return rows[kind];
        }
    }
    return rows[0];
}

void WorldMapScreen::AddIcons(unsigned kind) {
    AddIconsBorrowed(kind);
}
void WorldMapScreen::AddIconsBorrowed(const volatile unsigned& wanted) {
    void* entries[200];
    void* const seed = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u
        ? *reinterpret_cast<void**>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))) : nullptr;
    const int count = GatherVisibleIcons_5e4940(static_cast<void*>(::nfs::attrib::GameplayManager::Current()), entries, seed);
    const auto* const categories = MapIconCategories::Rows();
    unsigned added = 0;
    for (int index = 0; index < count; ++index) {
        void* const entry = entries[index];
        const unsigned id = At<unsigned short>(entry, 0);
        const auto& row = categories[id];
        if (row.visibilityMask == 0 || id != wanted) continue;
        const unsigned key = str::HashFormatted(row.itemFormat, added);
        AddIcon_5315a0(this, row.visibilityMask, key, entry);
        ++added;
    }
    if (added != 0) {
        const auto& row = categories[wanted];
        // The original reads the mask before the group caption key.
        const unsigned mask = row.visibilityMask;
        const unsigned groupName = row.groupNameKey;
        WorldMap_AddMapItemOption(this, groupName, mask);
    }
}
void WorldMapScreen::ShowLocations() {
    ClearSubtree(View(this)->legendMenu);
    AddIcons(10);
    AddIcons(8);
    AddIcons(9);
}
void WorldMapScreen::ShowEvents() {
    ClearSubtree(View(this)->legendMenu);
    AddIcons(1);
    AddIcons(2);
    AddIcons(3);
    AddIcons(4);
    AddIcons(5);
    AddIcons(6);
    AddIcons(7);
    AddIcons(13);
    AddIcons(14);
}
void WorldMapScreen::ShowPursuit() {
    MarkSubtree(FindCollection(Package(this), 0xa808e057u));
    MarkSubtree(FindCollection(Package(this), 0x95fdfc4eu));
    AddIcons(8);
    AddIcons(12);
    AddIcons(11);
    AddCops_531060(this);
    AddRoadBlocks();
}
} // namespace nfs::frontend
