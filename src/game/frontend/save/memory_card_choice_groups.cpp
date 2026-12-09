#include "game/frontend/widgets/feobject.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/save/memory_card_choice_keys.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/text/fewidestring.h"
#include "core/fill.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void Set_51a1e0(void* name, unsigned tag);
void Clear_51a230(void* name, unsigned tag);
void MarkSubtree(void* node);
void ClearSubtree(void* node);

using namespace memory_card_dialog_detail;

namespace {
void* ResolveChoiceEntry(const char* package, unsigned key) {
    if (package == nullptr) {
        return nullptr;
    }
    void* const owner = LookupName(Engine(), package);
    return owner == nullptr ? nullptr :
        FindByMatcher(owner, reinterpret_cast<const void*>(key));
}

// The raw Reset entry is observed by CompleteHeader as an opaque full EAX.
// Capture only these terminal calls; their accepted void signatures stay intact.
__attribute__((noipa)) unsigned MarkReply(void* node) {
    MarkSubtree(node);
    unsigned reply;
    asm volatile("" : "=a"(reply) :: "memory");
    return reply;
}

__attribute__((noipa)) unsigned ClearReply(void* node) {
    ClearSubtree(node);
    unsigned reply;
    asm volatile("" : "=a"(reply) :: "memory");
    return reply;
}

unsigned SelectChild(void* owner, unsigned key) {
    if (owner == nullptr) {
        return 0;
    }
    void* const child = static_cast<::nfs::frontend::FEObject*>(owner)->FindScript(reinterpret_cast<const void*>(key));
    if (child == nullptr) {
        return 0;
    }
    const unsigned reply = reinterpret_cast<unsigned>(
        static_cast<::nfs::frontend::FEObject*>(owner)->MakeScriptCurrent(child, 0));
    At<unsigned>(child, 0x10) = 0;
    return reply;
}
}  // namespace

void* MemoryCardDialogScreen::FindChoiceEntry(unsigned index, bool caption) {
    const char* const package = Package(this);
    const unsigned key = ChoiceKey(index, caption);
    return ResolveChoiceEntry(package, key);
}

__attribute__((noipa))
void MemoryCardDialogScreen::ApplyChoiceGroup(unsigned index,
                                            unsigned char visible,
                                            void* text) {
    unsigned reply = ApplyChoiceGroupOpaque(index, visible, text);
    asm volatile("" : "+a"(reply) :: "memory");
}

unsigned MemoryCardDialogScreen::ApplyChoiceGroupOpaque(
    unsigned index, unsigned char visible, void* text) {
    if (visible == 0) {
        const unsigned key = ChoiceKey(index, false);
        const char* const package = Package(this);
        Set_51a1e0(const_cast<char*>(package), key);
        (void)MarkReply(FindChoiceEntry(index, false));
        return MarkReply(FindChoiceEntry(index, true));
    }

    // Native holds the value before publishing +0x77 and before any lookup.
    // Keep that value independent of callback writes to its incoming word.
    void* heldText = text;
    asm volatile("" : "+r"(heldText) :: "memory");
    View(this)->groupActive = 1;
    if (heldText != nullptr) {
        void* const entry = FindChoiceEntry(index, true);
        if (entry != nullptr) {
            reinterpret_cast<FEWideString*>(static_cast<unsigned char*>(entry) + 0x64)
                ->AssignWide(static_cast<const unsigned short*>(heldText));
            At<unsigned>(entry, 0x1c) = At<unsigned>(entry, 0x1c) | 0x00400002u;
        }
    }

    const unsigned key = ChoiceKey(index, false);
    const char* const package = Package(this);
    Clear_51a230(const_cast<char*>(package), key);
    (void)ClearReply(FindChoiceEntry(index, false));
    const unsigned previousReply = ClearReply(FindChoiceEntry(index, true));
    const char* const selectionPackage = Package(this);
    if (selectionPackage == nullptr) {
        return previousReply;
    }
    return SelectChild(ResolveChoiceEntry(selectionPackage, 0x57689fddu), 0xde6eff34u);
}

void MemoryCardDialogScreen::ResetChoiceGroups() {
    (void)ResetChoiceGroupsOpaque();
}

unsigned MemoryCardDialogScreen::ResetChoiceGroupsOpaque() {
    View(this)->groupActive = 0;
    unsigned previousReply = 0;
    for (unsigned index = 0; index < 3; ++index) {
        previousReply = ApplyChoiceGroupOpaque(index, 0, nullptr);
    }
    return SelectResetChoice(previousReply);
}

unsigned MemoryCardDialogScreen::SelectResetChoice(unsigned previousReply) {
    const char* const package = Package(this);
    if (package == nullptr) {
        return previousReply;
    }
    // Native holds the wrapper before its name scan, then rereads its engine
    // for the idle fallback after the active lookup callback.
    void* const wrapper = Engine();
    if (TextLength(package) == 0) {
        return 0;
    }

    void* owner;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        owner = FEPackageManager::Current()->FindPackage(package);
    } else {
        auto* const engine = At<FEngine*>(wrapper, 0);
        owner = engine->activePackages.FindByName(package);
        if (owner == nullptr) {
            auto* const refreshedEngine = At<FEngine*>(wrapper, 0);
            owner = refreshedEngine->FindIdlePackage(package);
        }
    }
    if (owner != nullptr) {
        void* const entry = FindByMatcher(owner, reinterpret_cast<const void*>(0x07f9dca9u));
        return SelectChild(entry, 0x0016a259u);
    }
    return 0;
}
}  // namespace nfs::frontend
