#include "core/original_data/shared/online_mixed_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/fill.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::sweep48 { void NFS_THISCALL PopModal_5425d0(void*); }
namespace nfs::frontend {
unsigned char NFS_THISCALL NameMatches_516b90(void*, const char*);
void* NFS_THISCALL LiftFileToFront_585820(void*, const char*);
constinit DialogDescriptor OwnedDialogSession::published_{{}, 2, {}, nullptr, {}, 0, {}, 0, 0};
namespace {
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
volatile DialogDescriptor* PublishedFields() { return &OwnedDialogSession::Published(); }
void* Registry() { return Cell<void*>(NFS_AT(publishedFrontendController)); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
using Compare = int(const char*, const char*);
using Match = unsigned char NFS_THISCALL(void*, const char*);
using Find = void* NFS_THISCALL(void*, const char*);
using BindFactory = void(const char*, void*);
using PushModal = void NFS_THISCALL(void*, const char*, void*, void*);
using PopModal = void NFS_THISCALL(void*);
}

void OwnedDialogSession::NormalizePackage(DialogDescriptor* descriptor) {
    volatile DialogDescriptor* fields = descriptor;
    const char* const given = fields->packageName;
    const char* selected;
    if (given != nullptr && *given != '\0') {
        if (::nfs::Named<Compare>(&::nfs::str::Compare)(given, Text(NFS_AT(animatingFlagName))) == 0)
            selected = Text(NFS_AT(rdata_0089F7B4));
        else if (::nfs::Named<Compare>(&::nfs::str::Compare)(given, Text(NFS_AT(rdata_0089B32C))) == 0)
            selected = Text(NFS_AT(rdata_0089E580));
        else if (::nfs::Named<Compare>(&::nfs::str::Compare)(given, Text(NFS_AT(rdata_0089EC24))) == 0)
            selected = Text(NFS_AT(rdata_0089F794));
        else selected = given;
    } else if (Cell<unsigned>(NFS_AT(publishedGameFlow) + 0x20) == 6)
        selected = Text(NFS_AT(rdata_0089736C));
    else selected = Text(NFS_AT(rdata_0089E580));
    fields->packageName = selected;
}

void OwnedDialogSession::Publish(DialogDescriptor* descriptor) {
    const unsigned token = Cell<unsigned>(NFS_AT(data_008F42BC));
    // Forward MOVSD preserves the native overlap behavior and complete record.
    ::nfs::CopyWords(&Published(), descriptor, 0x90);
    PublishedFields()->ownerToken = token;
    Cell<unsigned>(NFS_AT(data_008F42BC)) = token + 1;
}

void OwnedDialogSession::OpenPublished() {
    const char* const factoryName = PublishedFields()->packageName;
    ::nfs::CodeAt<BindFactory>(0x00571f30)(factoryName,
                                       ::nfs::CodeAddress<void*>(0x00598330));
    if (PublishedFields()->kind == 4) {
        void* player = Cell<void*>(NFS_AT(bss_0091CF90));
        const int slot = *reinterpret_cast<volatile signed char*>(static_cast<unsigned char*>(player) + 0xc);
        unsigned bit = 0;
        if (slot == 0) bit = 1;
        else if (slot == 1) bit = 2;
        else if (slot == 2) bit = 4;
        else if (slot == 3) bit = 8;
        void* const registry = Registry();
        const char* const name = PublishedFields()->packageName;
        ::nfs::CodeAt<PushModal>(0x00542530)(registry, name,
                                         &Published(), reinterpret_cast<void*>(bit));
    } else {
        const char* const name = PublishedFields()->packageName;
        void* const registry = Registry();
        ScreenPackageStack::Push(registry, name, &Published(), nullptr, 0);
    }
}

void* OwnedDialogSession::Show(void* descriptor) {
    auto* record = static_cast<DialogDescriptor*>(descriptor);
    NormalizePackage(record);
    const unsigned oldOwner = PublishedFields()->ownerToken;
    if (oldOwner != 0) Dismiss(reinterpret_cast<void*>(oldOwner));
    Publish(record);
    OpenPublished();
    // A nested callback may replace or dismiss the owner during opening.
    return reinterpret_cast<void*>(PublishedFields()->ownerToken);
}

unsigned OwnedDialogSession::Dismiss(void* owner) {
    const unsigned currentOwner = PublishedFields()->ownerToken;
    if (currentOwner != reinterpret_cast<unsigned>(owner)) return currentOwner;
    const char* const name = PublishedFields()->packageName;
    void* const matchingRegistry = Registry();
    if (::nfs::Named<Match>(&::nfs::frontend::NameMatches_516b90)(matchingRegistry, name) != 0) {
        if (PublishedFields()->kind == 4)
            ::nfs::Named<PopModal>(&::nfs::sweep48::PopModal_5425d0)(Registry());
        else ScreenPackageStack::Pop(Registry(), 1);
    }
    void* const registry = Registry();
    PublishedFields()->ownerToken = 0;
    return ScreenEventQueue::QueueWithDefaultCommand(
        static_cast<ScreenPackageStack*>(registry), reinterpret_cast<void*>(0xd731d75eu), nullptr, 0);
}

unsigned OwnedDialogSession::Resolve(unsigned ownerToken) {
    if (PublishedFields()->ownerToken != ownerToken) return 0;
    const char* const name = PublishedFields()->packageName;
    void* const manager = Cell<void*>(NFS_AT(bss_0091D21C));
    void* package = ::nfs::Named<Find>(&::nfs::frontend::LiftFileToFront_585820)(manager, name);
    if (package == nullptr) return 0;
    return *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(package) + 0x1c);
}
}  // namespace nfs::frontend
