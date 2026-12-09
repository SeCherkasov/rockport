#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/engine/fengine.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashFormatted(const char*, ...);
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::frontend {
char* CopyString_56bc30(char*, unsigned, unsigned);
namespace {
OptionRow* AllocateMouseRow() {
    auto* row = static_cast<OptionRow*>(::nfs::memory::runtime::Allocate(sizeof(OptionRow)));
    if (row != nullptr) {
        auto* const fields = static_cast<volatile OptionRow*>(row);
        fields->widgets.next = &row->widgets;
        fields->widgets.previous = &row->widgets;
        fields->mouseWidget = nullptr;
        fields->unk_24 = 0;
        fields->unk_20 = 0;
        fields->unk_1c = 0;
        fields->unk_18 = 0;
        fields->enabled = 1;
        fields->table = NFS_AT(rdata_0089D344, 0x14);
    }
    return Opaque(row);
}
EATraxRow* AllocateSongRow() {
    auto* row = static_cast<EATraxRow*>(::nfs::memory::runtime::Allocate(sizeof(EATraxRow)));
    if (row != nullptr) {
        auto* const fields = static_cast<volatile EATraxRow*>(row);
        fields->text.columns.next = &row->text.columns;
        fields->text.columns.previous = &row->text.columns;
        fields->track = 0;
        fields->text.enabled = 1;
        fields->text.table = NFS_AT(rdata_0089D344, 0x10);
        fields->playability = 0;
    }
    return Opaque(row);
}
}
unsigned UIEATraxScreen::PlayabilityCaption(unsigned char value) {
    switch (value) {
    case 0: return 0x9cce9f86u;
    case 1: return 0x5278c50bu;
    case 2: return 0x5c1b351cu;
    case 3: return 0x9cce64c4u;
    default: return 0;
    }
}
void* UIEATraxScreen::FindWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    // Each inlined lookup holds the registry through strlen and both fallbacks.
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    const char* walk = package;
    while (*walk != '\0') {
        ++walk;
        asm volatile("" : "+r"(walk));
    }
    if (walk == package) return nullptr;
    void* owner;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        owner = FEPackageManager::Current()->FindPackage(package);
    } else {
        auto* const engine = *static_cast<FEngine* volatile*>(registry);
        owner = engine->activePackages.FindByName(package);
        if (owner == nullptr)
            owner = (*static_cast<FEngine* volatile*>(registry))->FindIdlePackage(package);
    }
    if (owner == nullptr) return nullptr;
    return static_cast<FEPackage*>(owner)->FindObjectByHash(key);
}
void UIEATraxScreen::BuildMouseRows() {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    for (int index = 0; index < fields->visibleRows; ++index) {
        auto* const row = AllocateMouseRow();
        const char* const firstPackage = fields->base.packageName;
        const unsigned key = str::HashFormatted(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089EAE8)), index + 1);
        static_cast<volatile OptionRow*>(row)->mouseWidget = FindWidget(firstPackage, key);
        constexpr unsigned columns[] = {
            0xe454e9a5u, 0x66646fc4u, 0x2890c8afu, 0x77bd189eu, 0xf3ebdc4eu};
        for (unsigned column : columns) {
            void* const widget = FindWidget(fields->base.packageName, column + static_cast<unsigned>(index));
            OptionRow::AppendWidget(row, widget, true);
        }
        tracks.AdoptRow(row);
    }
}
void UIEATraxScreen::AppendSongCaptions(EATraxRow* row, int index) {
    // Keep the settings source through the three callbacks, but reload track and
    // pool before each caption exactly as 5509E2/550A03/550A1A do.
    auto* const records = static_cast<volatile EATraxSettings*>(CurrentSettings())->playlist;
    OptionTextDatum::AppendColumn(row, static_cast<volatile EATraxSong*>(Song(records[index].track))->title);
    OptionTextDatum::AppendColumn(row, static_cast<volatile EATraxSong*>(Song(records[index].track))->artist);
    // Third native lookup reverses the two loads: pool 550A1A, track 550A20.
    auto* const pool = attrib::detail::licensedMusicStorage.first;
    const unsigned track = records[index].track;
    auto* const song = *reinterpret_cast<EATraxSong* volatile*>(pool + track);
    OptionTextDatum::AppendColumn(row, static_cast<volatile EATraxSong*>(song)->album);
    auto* const fields = static_cast<volatile EATraxRow*>(row);
    fields->track = records[index].track;
    const unsigned char value = records[index].playability;
    fields->playability = value;
    char caption[0x80];
    CopyString_56bc30(caption, 0x80, PlayabilityCaption(value));
    OptionTextDatum::AppendColumn(row, caption);
}
void UIEATraxScreen::BuildSongRows() {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    for (int index = 0; index < fields->trackCount; ++index) {
        auto* const row = AllocateSongRow();
        tracks.AppendDatum(row);
        char digits[8];
        str::FormatIgnoringSize(digits, 8,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D368)), index + 1);
        OptionTextDatum::AppendColumn(row, digits);
        AppendSongCaptions(row, index);
    }
}
void UIEATraxScreen::PublishHeader(unsigned hash) {
    void* const widget = static_cast<volatile UIEATraxScreen*>(this)->header;
    if (widget == nullptr) return;
    auto* const bytes = static_cast<unsigned char*>(widget);
    auto& flags = *reinterpret_cast<volatile unsigned*>(bytes + 0x1c);
    flags = flags | 0x400000u;
    *reinterpret_cast<volatile unsigned*>(bytes + 0x60) = hash;
    void* const listener = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        using Notify = void NFS_THISCALL(void*, void*);
        auto* const table = *static_cast<Notify***>(listener);
        table[0](listener, widget);
    }
    flags = (flags & ~2u) | 0x400000u;
}
void UIEATraxScreen::RefreshHeader() {
    const unsigned char mode = *reinterpret_cast<volatile unsigned char*>(&CurrentSettings()->playbackOrder);
    PublishHeader(mode == 0 ? 0x4ca36b89u : mode == 1 ? 0xa9c9c8f7u : 0);
}
void UIEATraxScreen::BuildRows() {
    BuildMouseRows();
    BuildSongRows();
    tracks.RefreshLayout(1);
    RefreshHeader();
}
}  // namespace nfs::frontend
