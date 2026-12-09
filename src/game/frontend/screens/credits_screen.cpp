#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/credits_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void HeapFree(void* block); }

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* setup);
void NFS_THISCALL FreeBlock_5200f0(void* field);
namespace {
struct CreditsDestruction {
    CreditsScreen* screen;
    volatile bool basePending = false;
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Operate(void* payload);
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) CompleteBase(void* payload) {
        auto& state = *static_cast<CreditsDestruction*>(payload);
        if (state.basePending) {
            state.basePending = false;
            state.screen->base.Destroy();
        }
    }
};
}  // namespace

// The constructor's own two cleanup credits retain the block and then the base.
// 0x00586290 MenuScreen::MenuScreen: thiscall, `ret 0x4`.
using Base532e90Fn = void* NFS_THISCALL(void* self, void* record);
// 0x00516AF0 cFEng::FindPackage: thiscall, `ret 0x4`.
// 0x005B8550 FEPackage::FindObjectByHash: thiscall, `ret 0x4`.
// 0x00514C70 FEngSetInvisible: cdecl, one stack word.

// 0x00532E90, 258 bytes. Constructor (factory 0x00571B00, destructor
// 0x00532FC0 below). The menu screen base takes the
// record, vtable 0x0089DAEC goes in, the byte +0x2C and the words +0x30,
// +0x38, +0x3C, +0x40, +0x44 are cleared. By bit 18 of +0x12C of the
// object 0x0091CF90 points at, one of two objects of the package named at
// +0x10 is hidden (0xEB4CF244 when clear, 0x0BF41045 when set; null when
// the name, the package or the object is missing) and the matching
// message is queued on the cFEng at 0x0091CADC for that package with -4
// and 0xFF (0x8CB81F09 when clear, 0x3111B806 when set). The package name
// is read once before the branch for the lookup and again after the hide
// for the message. Own cleanup actions 86F768/86F760 release +3C then the base. Thiscall,
// `ret 0x4`.
namespace {
struct CreditsConstruction {
    CreditsScreen* const screen;
    void* const record;
    volatile int stage = -1;
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Operate(void* payload);
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseOne(void* payload) {
        auto& state = *static_cast<CreditsConstruction*>(payload);
        const int stage = state.stage;
        state.stage = stage - 1;
        if (stage == 1) {
            FreeBlock_5200f0(&state.screen->field_3c);
        } else if (stage == 0) {
            state.screen->base.Destroy();
        }
    }
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseRemaining(void* payload) {
        if (static_cast<CreditsConstruction*>(payload)->stage >= 0) {
            platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
        }
    }
};
}  // namespace

CreditsScreen* NFS_THISCALL CreditsScreen::Construct(CreditsScreen* self, void* record) {
    // Native captures incoming S4 before calling the base; it is not reused.
    CreditsConstruction state{self, record};
    platform::RunWithRuntimeCleanup(CreditsConstruction::Operate,
        CreditsConstruction::ReleaseRemaining, &state);
    return self;
}
void CreditsConstruction::Operate(void* payload) {
    auto& state = *static_cast<CreditsConstruction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CreditsScreen*>(self);
    void* const record = state.record;
    ::nfs::Named<Base532e90Fn>(&::nfs::frontend::ConstructBaseScreen_586290)(self, record);
    fields->base.table = NFS_AT(rdata_0089DAE0, 0xc);
    fields->field_2c = 0;
    fields->field_30 = 0;
    fields->field_38 = 0;
    state.stage = 0;
    fields->field_3c = 0;
    fields->field_40 = 0;
    fields->field_44 = 0;
    void* const player = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    const unsigned flags = *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(player) + 0x12c);
    void* const name = const_cast<char*>(fields->base.packageName);
    const bool set = ((flags >> 0x12) & 1u) != 0;
    state.stage = 1;
    const unsigned hash = set ? 0x0bf41045u : 0xeb4cf244u;
    const unsigned message = set ? 0x3111b806u : 0x8cb81f09u;
    void* object = nullptr;
    if (name != nullptr) {
        void* const feng = *reinterpret_cast<void* const volatile*>(NFS_AT(publishedFrontendController));
        void* const package = ScreenPackageStack::FindPackage(
            static_cast<const ScreenPackageStack*>(feng), static_cast<const char*>(name));
        if (package != nullptr) {
            object = static_cast<FEPackage*>(package)->FindObjectByHash(hash);
        }
    }
    FEObject::HideTree(reinterpret_cast<FEObject*>(object));
    void* const messageName = const_cast<char*>(fields->base.packageName);
    void* const feng = *reinterpret_cast<void* const volatile*>(NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(feng), message,
        static_cast<const char*>(static_cast<const void*>(messageName)), -4, 0xff);
    state.stage = -1;
}

void CreditsScreen::Destroy() {
    CreditsDestruction state{this};
    platform::RunWithRuntimeCleanup(CreditsDestruction::Operate,
        CreditsDestruction::CompleteBase, &state);
}
void CreditsDestruction::Operate(void* payload) {
    auto& state = *static_cast<CreditsDestruction*>(payload);
    auto* const fields = static_cast<volatile CreditsScreen*>(state.screen);
    fields->base.table = NFS_AT(rdata_0089DAE0, 0xc);
    void* const block = reinterpret_cast<void*>(fields->field_3c);
    state.basePending = true;
    if (block != nullptr) {
        ::nfs::memory::HeapFree(block);
        fields->field_3c = 0;
    }
    state.basePending = false;
    state.screen->base.Destroy();
}
CreditsScreen* CreditsScreen::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
void NFS_THISCALL CreditsScreen::DestroyStorage(CreditsScreen* self) {
    self->Destroy();
}
CreditsScreen* NFS_THISCALL CreditsScreen::DeleteStorage(CreditsScreen* self, unsigned flags) {
    return self->Delete(flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00532e90, nfs::frontend::CreditsScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x00532e90, nfs::frontend::CreditsScreen::Construct);
NFS_BIND_CODE(0x00532fc0, nfs::frontend::CreditsScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00532fc0, nfs::frontend::CreditsScreen::DestroyStorage);
NFS_BIND_CODE(0x00532fa0, nfs::frontend::CreditsScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00532fa0, nfs::frontend::CreditsScreen::DeleteStorage);
