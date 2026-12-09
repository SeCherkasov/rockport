#include "core/hook.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/widgets/icon_panel.h"
#include "game/memory/runtime_memory.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
unsigned Hash_5af190(const char*);
void* SelectByName(const char*, const void*);
}  // namespace nfs::frontend
namespace nfs::frontend {
namespace {
void* RingHead(IconPanel* panel) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(panel) + 4u);
}

struct PanelConstruction {
    IconPanel* panel;
    const char* const& collection;
    const char* const& firstName;
    void* const& context;
    const char* const& secondName;
    const unsigned char& wrap;
    volatile bool armed = false;
};

void ReleaseRingCredit(void* payload) {
    auto& state = *static_cast<PanelConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(RingHead(state.panel))->Clear();
    }
}

void ConstructPanel(void* payload) {
    auto& state = *static_cast<PanelConstruction*>(payload);
    auto* const fields = static_cast<volatile IconPanel*>(state.panel);
    void* const head = RingHead(state.panel);
    fields->table = NFS_AT(rdata_0089CDE0);
    fields->firstLink = head;
    fields->lastLink = head;
    void* const context = static_cast<void* const volatile&>(state.context);
    const unsigned char wrap = static_cast<const volatile unsigned char&>(state.wrap);
    state.armed = true;
    fields->selected = nullptr;
    fields->masterElement = nullptr;
    const char* const collection = static_cast<const char* const volatile&>(state.collection);
    fields->collection = collection;
    fields->nextImageIndex = 1;
    fields->horizontal = 1;
    fields->selectionDirty = 1;
    fields->inputLive = 1;
    const char* const firstName = static_cast<const char* const volatile&>(state.firstName);
    fields->context = context;
    fields->spacingWord = 0x41200000u;
    fields->wrap = wrap;

    const unsigned firstKey = Hash_5af190(firstName);
    const char* const firstCollection = fields->collection;
    void* const master = SelectByName(firstCollection, reinterpret_cast<const void*>(firstKey));
    const char* const secondName = static_cast<const char* const volatile&>(state.secondName);
    fields->masterElement = master;
    const unsigned secondKey = Hash_5af190(secondName);
    const char* const secondCollection = fields->collection;
    fields->hitRegion = SelectByName(secondCollection, reinterpret_cast<const void*>(secondKey));
    state.armed = false;
}
}  // namespace

void IconPanel::Initialize(const char* collection, const char* firstName,
                           void* context, const char* secondName, unsigned char wrap) {
    InitializeArguments(collection, firstName, context, secondName, wrap);
}

IconPanel* IconPanel::InitializeArguments(const char* const& collection,
                                    const char* const& firstName,
                                    void* const& context,
                                    const char* const& secondName,
                                    const unsigned char& wrap) {
    PanelConstruction state{this, collection, firstName, context, secondName, wrap};
    platform::RunWithRuntimeCleanup(ConstructPanel, ReleaseRingCredit, &state);
    return this;
}

void IconPanel::Destroy() {
    DestroyWithReply();
}

containers::RingLinks* IconPanel::DestroyWithReply() {
    auto* const fields = static_cast<volatile IconPanel*>(this);
    fields->table = NFS_AT(rdata_0089CDE0);
    return reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(RingHead(this))->Clear();
}

IconPanel* IconPanel::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

IconPanel* IconPanel::DeleteBorrowed(const volatile unsigned char* flags) {
    DestroyWithReply();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

IconPanel* NFS_THISCALL IconPanel::DeleteStorage(IconPanel* panel, unsigned flags) {
    return panel->DeleteBorrowed(
        reinterpret_cast<const volatile unsigned char*>(&flags));
}

IconPanel* NFS_THISCALL IconPanel::InitializeStorage(IconPanel* panel,
    const char* collection, const char* firstName, void* context,
    const char* secondName, unsigned char wrap) {
    return panel->InitializeArguments(collection, firstName, context, secondName, wrap);
}

containers::RingLinks* NFS_THISCALL IconPanel::DestroyStorage(void* storage) {
    return static_cast<IconPanel*>(storage)->DestroyWithReply();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00592ae0, nfs::frontend::IconPanel::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00592ae0, nfs::frontend::IconPanel::InitializeStorage);

NFS_BIND_CODE(0x00528000, nfs::frontend::IconPanel::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00528000, nfs::frontend::IconPanel::DestroyStorage);

NFS_BIND_CODE(0x00528100, nfs::frontend::IconPanel::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00528100, nfs::frontend::IconPanel::DeleteStorage);
