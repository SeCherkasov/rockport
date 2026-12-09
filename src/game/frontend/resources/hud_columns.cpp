#include "game/frontend/resources/hud_customization_index.h"
#include "game/frontend/resources/hud_columns.h"
#include "game/frontend/resources/hud_customization.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/frontend/widgets/feobject.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char* format, ...); }
namespace nfs::frontend {
void* SelectByName(const char* screen, const void* nodeKey);
void* SelectNodeOfKind1_5251a0(const char* screen, const void* nodeKey);
void SetField24_515b90(void* node, unsigned handle);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct ColumnStyle {
    unsigned nodeKey;
    int colourSlot;
};
constexpr ColumnStyle Styles[HudColumnResources::Count] = {
    {0x05d19f25u, 0x85}, {0x309878bcu, 0x87}, {0xc62ad685u, 0x87},
    {0xf0250dacu, 0x86}, {0x6d5ece44u, 0x86}
};

}

HudColumnResources& HudColumnResources::Shared() {
    static constinit HudColumnResources columns{};
    return columns;
}

void HudColumnResources::PrepareHandles() {
    const int index = static_cast<int>(::nfs::frontend::HudCustomizationIndex());
    handles[0] = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008A1C48)), index);
    // The pending handle is sampled after the first hash callback.
    handles[1] = HudResourceLoadState::Shared().dragLineHandle;
    handles[2] = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008A1C34)), index);
    handles[3] = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008A1C20)), index);
    handles[4] = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008A1C0C)), index);
}

void HudColumnResources::QueueLoad(HudResourceManager& owner) {
    file::StreamEntryRequests::LoadTextures(
        const_cast<const unsigned*>(handles), Count,
        HudResourceManager::CompleteHudColumns, &owner, 0);
}

void HudColumnResources::ReleaseHandles() {
    file::StreamPackEntryResidency::ReleaseTextureReferences(
        const_cast<const unsigned*>(handles), Count);
    for (volatile unsigned& handle : handles) handle = 0;
}

void HudColumnResources::PublishColour(unsigned nodeKey, int colourSlot) {
    const int mode = HudResourceLoadState::Shared().mode;
    const unsigned colour = HudCustomization::ReadColour(mode, colourSlot);
    if (colour == 0) return;
    const char* const screen = HudResourceLoadState::Shared().screen;
    auto* const node = static_cast<FEObject*>(SelectByName(screen, reinterpret_cast<const void*>(nodeKey)));
    FEObject::PublishPackedColor(node, colour);
}

void HudColumnResources::BindHandle(unsigned column, unsigned nodeKey) {
    // Native 58C9A9 holds this word before the screen read and node lookup.
    const unsigned heldHandle = handles[column];
    const char* const screen = HudResourceLoadState::Shared().screen;
    void* const node = SelectNodeOfKind1_5251a0(screen, reinterpret_cast<const void*>(nodeKey));
    SetField24_515b90(node, heldHandle);
}

void HudColumnResources::ApplyToScreen() {
    for (unsigned column = 0; column < Count; ++column) {
        const ColumnStyle& style = Styles[column];
        PublishColour(style.nodeKey, style.colourSlot);
        BindHandle(column, style.nodeKey);
    }
    PublishColour(0xc3383b63u, 0x87);
}

void HudResourceManager::BeginColumnLoad() {
    auto& columns = HudColumnResources::Shared();
    columns.PrepareHandles();
    columns.QueueLoad(*this);
}

void HudResourceManager::ApplyColumns() {
    HudColumnResources::Shared().ApplyToScreen();
    AdvanceLoad();
}

void HudResourceManager::CompleteHudColumns(void* context) {
    void* const heldContext = static_cast<void* volatile&>(context);
    static_cast<HudResourceManager*>(heldContext)->ApplyColumns();
}
}
