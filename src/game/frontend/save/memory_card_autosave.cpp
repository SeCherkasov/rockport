#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
bool CurrentChildHasKey_524a10(const char*, const void*, const void*);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
// Borrowed native prefixes; aliasing callers do not transfer their ownership.
struct __attribute__((may_alias)) EngineReference {
    FEngine* engine;
};
struct __attribute__((may_alias)) AutosaveScript {
    unsigned char unk_00[0x30];
    unsigned key;
};
struct __attribute__((may_alias)) AutosaveWidget {
    unsigned char unk_00[0x54];
    AutosaveScript* script;
};
static_assert(offsetof(AutosaveScript, key) == 0x30);
static_assert(offsetof(AutosaveWidget, script) == 0x54);

volatile EngineReference* Registry() {
    return Global<EngineReference*>(NFS_AT(publishedFrontendController));
}
const char* OverlayName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089B760));
}
const char* MailboxName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089B72C));
}
void* Message(unsigned key) {
    return reinterpret_cast<void*>(key);
}
FEPackage* FindActivePackage(const char* name) {
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        return FEPackageManager::Current()->FindPackage(name);
    }
    FEngine* const engine = Registry()->engine;
    return engine->activePackages.FindByName(name);
}
// Hold the wrapper across hash/queue callbacks, but fetch its engine anew for
// every delivery and fetch the held node's successor after that delivery.
void BroadcastAutosave(volatile EngineReference* registry, unsigned key) {
    const unsigned chain = reinterpret_cast<unsigned>(registry->engine) +
                           offsetof(FEngine, activePackages);
    if (chain == 0) {
        return;
    }
    auto* const packages = reinterpret_cast<volatile FEPackageList*>(chain);
    FEPackage* package = packages->head;
    while (package != nullptr) {
        registry->engine->QueueMessage(Message(key), nullptr, package,
                                       Message(0xfffffffcu), nullptr);
        package = static_cast<volatile FEPackage*>(package)->next;
    }
}
}  // namespace

void MemoryCard::EnsureAutoSaveOverlay() {
    if (FindActivePackage(OverlayName()) == nullptr) {
        Registry()->engine->FindOrLoadLeaf(OverlayName(), 0x68, nullptr);
    }
    volatile EngineReference* const registry = Registry();
    const unsigned show = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B758)));
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(const_cast<EngineReference*>(registry)), Message(show),
        OverlayName(), -4, 0xff);
}

unsigned MemoryCard::ChooseAutoSaveAnnouncement() {
    void* const profile = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned char wide = At<unsigned char>(At<void*>(profile, 0x10), 0x34);
    void* const session = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    auto* const parameters = session == nullptr ? nullptr :
        At<race::RaceParameters*>(session, 0x1968);
    if (parameters != nullptr && parameters->ReadFlag(0x8cb01abfu, 4) != 0) {
        return str::HashUpperUnsigned(reinterpret_cast<const char*>(
            wide != 0 ? NFS_AT(rdata_0089B74C) : NFS_AT(rdata_0089B740)));
    }
    if (FindActivePackage(MailboxName()) != nullptr ||
        attrib::GameplayManager::Current()->GetHasPendingSMS() != 0) {
        const unsigned announce = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B708)));
        volatile EngineReference* const registry = Registry();
        const unsigned hide = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B6F8)));
        BroadcastAutosave(registry, hide);
        return announce;
    }
    return str::HashUpperUnsigned(reinterpret_cast<const char*>(
        wide != 0 ? NFS_AT(rdata_0089B720) : NFS_AT(rdata_0089B714)));
}

void MemoryCard::ShowAutoSaveIcon() {
    volatile MemoryCard* const card = this;
    if (card->field_2d != 0) {
        return;
    }
    card->field_2d = 1;
    EnsureAutoSaveOverlay();
    const unsigned announcement = ChooseAutoSaveAnnouncement();
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(const_cast<EngineReference*>(Registry())),
        Message(announcement), OverlayName(), -4, 0xff);
}

void MemoryCard::FinishAutoSaveIcon() {
    volatile MemoryCard* const card = this;
    if (card->field_2d == 0) {
        return;
    }
    card->field_2d = 0;
    volatile EngineReference* const registry = Registry();
    const unsigned done = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B788)));
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(const_cast<EngineReference*>(registry)), Message(done),
        OverlayName(), -4, 0xff);
    volatile EngineReference* const nextRegistry = Registry();
    const unsigned finished = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B778)));
    BroadcastAutosave(nextRegistry, finished);
}

bool MemoryCard::IsAutoSaveIconVisible() {
    if (static_cast<volatile MemoryCard*>(this)->field_2d != 0) {
        return true;
    }
    const unsigned leave = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CD6C)));
    const unsigned group = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CD58)));
    void* const package = LookupName(
        const_cast<EngineReference*>(Registry()), OverlayName());
    if (package != nullptr) {
        auto* const widget = static_cast<AutosaveWidget*>(
            FindByMatcher(package, Message(group)));
        if (widget != nullptr) {
            volatile AutosaveScript* const script =
                static_cast<volatile AutosaveWidget*>(widget)->script;
            if (script != nullptr && script->key == leave) {
                return true;
            }
        }
    }
    const unsigned appear = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CD50)));
    const unsigned freshGroup = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CD58)));
    return CurrentChildHasKey_524a10(OverlayName(), Message(freshGroup), Message(appear));
}
}  // namespace nfs::frontend
