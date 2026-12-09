#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/sim/registered_interface.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/frontend/legacy/minimap.h"
#include "core/hook.h"
#include "game/frontend/widescreen.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NFS_THISCALL ShiftAttachedRows(void*, char); }
namespace nfs::frontend {
namespace {
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(p)) + offset);
}
void* Notifier() { return At<Pointer>(reinterpret_cast<void*>(NFS_AT(publishedFrontendController))); }
unsigned Notify(void* manager, unsigned key, const char* package) {
    return ScreenEventQueue::QueueWithDefaultCommand(
        static_cast<ScreenPackageStack*>(manager), reinterpret_cast<void*>(key), package, 0);
}
}
unsigned FEngHud::FadeAll(unsigned char active) {
    void* const firstManager = Notifier();
    const char* const firstPackage = static_cast<const volatile FEngHud*>(this)->screen;
    Notify(firstManager, active ? 0xbcc00f05u : 0x54c20a66u, firstPackage);
    const char* const secondPackage = static_cast<const volatile FEngHud*>(this)->screen;
    const char* const word = reinterpret_cast<const char*>(active ? NFS_AT(rdata_008A05B8) : NFS_AT(rdata_008A0510));
    void* const secondManager = Notifier();
    const unsigned hash = str::HashUpperUnsigned(word);
    return Notify(secondManager, hash, secondPackage);
}
void FEngHud::RefreshEdgeGroups() {
    // Retain the accepted FixHUD positioning and cache policy.
    struct Group { void* object = nullptr; float x = 0, y = 0; };
    static Group groups[2];
    constexpr unsigned hashes[2] = {0x1603009eu, 0x5d0101f1u};
    for (unsigned i = 0; i < 2; ++i) {
        void* object = FEPackage::FindCurrentObjectByHash(
            static_cast<const volatile FEngHud*>(this)->screen, hashes[i]);
        if (!object) continue;
        Group& group = groups[i];
        if (group.object != object) {
            group.object = object;
            CodeAt<void(void*, float*, float*)>(0x00524ee0u)(object, &group.x, &group.y);
        }
        CodeAt<void(void*, float, float)>(0x00525050u)(object,
            group.x + (i ? widescreen::HudOffset() : -widescreen::HudOffset()), group.y);
    }
}
void FEngHud::SetWideScreenMode() {
    const unsigned char expanded = 1u;
    static void* lastHud = nullptr;
    static unsigned lastWidth = 0, lastHeight = 0;
    const bool resized = lastHud != this || lastWidth != widescreen::Width() || lastHeight != widescreen::Height();
    lastHud = this;
    lastWidth = widescreen::Width();
    lastHeight = widescreen::Height();
    if (static_cast<volatile FEngHud*>(this)->wideScreenMode == expanded && !resized) return;
    static_cast<volatile FEngHud*>(this)->wideScreenMode = expanded;
    void* const manager = Notifier();
    const char* const package = static_cast<const volatile FEngHud*>(this)->screen;
    Notify(manager, expanded ? 0x62ed04ecu : 0x53ec068cu, package);
    RefreshEdgeGroups();
    void* const rows = static_cast<volatile FEngHud*>(this)->minimap;
    if (rows != nullptr) math::ShiftAttachedRows(rows, expanded ? 1 : 0);
}
unsigned FEngHud::ResourceStatus() const {
    const unsigned kind = static_cast<unsigned>(static_cast<const volatile FEngHud*>(this)->kind);
    bool ready = false;
    if (HudResourceManager::Shared().state == HudResourceManager::State::Ready) {
        const int current = HudResourceLoadState::Shared().mode;
        ready = kind == 4 ? current == 3 : kind == 6 ? current == 5 : static_cast<unsigned>(current) == kind;
    }
    return (kind & 0xffffff00u) | static_cast<unsigned>(ready);
}
void FEngHud::RefreshMiniMapItems() {
    void* const list = static_cast<volatile FEngHud*>(this)->minimap;
    if (list != nullptr) static_cast<Minimap*>(list)->ClearItemElements();
}
unsigned char FEngHud::StateByte() const { return static_cast<const volatile FEngHud*>(this)->stateByte; }
void FEngHud::SetStateByte(unsigned char value) {
    if (static_cast<volatile FEngHud*>(this)->stateByte != value) static_cast<volatile FEngHud*>(this)->stateByte = value;
}
void FEngHud::SetHasTurbo(unsigned char value) { static_cast<volatile FEngHud*>(this)->hasTurbo = value; }
bool FEngHud::FindInterface(unsigned callback, void** output) {
    volatile unsigned outputArgument = reinterpret_cast<unsigned>(output);
    return (FindRegisteredInterface(callback, &outputArgument) & 0xffu) != 0;
}
unsigned long long FEngHud::FindRegisteredInterface(unsigned callback, volatile unsigned* outputArgument) {
    void* const registry = static_cast<volatile FEngHud*>(this)->field_4;
    void* const found = stl::SortedFindValue8(registry, callback);
    // The pointer-to-output is read after the registry provider, from actual S4.
    void* const output = reinterpret_cast<void*>(*outputArgument);
    At<Pointer>(output) = found;
    const unsigned bits = reinterpret_cast<unsigned>(found);
    const unsigned reply = (bits & 0xffffff00u) | static_cast<unsigned>(found != nullptr);
    // The native entry leaves the late-read, held output pointer in ECX.
    // Pack it before returning; do not reread S4 after an aliasing store.
    return (static_cast<unsigned long long>(reinterpret_cast<unsigned>(output)) << 32) | reply;
}
}


namespace nfs::frontend {
unsigned __attribute__((noipa, force_align_arg_pointer))
FEngHud::FadePresentationBody(FEngHud* self, volatile unsigned* incoming) { return self->FadeAll(*reinterpret_cast<volatile unsigned char*>(incoming)); }
unsigned long long __attribute__((noipa, force_align_arg_pointer))
FEngHud::FindZoneTriggerBody(FEngHud* self, volatile unsigned* incoming) {
    return self->FindRegisteredInterface(sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::MenuZoneTrigger>(), incoming);
}
unsigned long long __attribute__((noipa, force_align_arg_pointer))
FEngHud::FindRaceOverMessageBody(FEngHud* self, volatile unsigned* incoming) {
    return self->FindRegisteredInterface(sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::RaceOverMessage>(), incoming);
}
#define HUD_CELL_BODY(body, cleanup) \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #cleanup \
                 : : "i"(&body) : "eax", "memory")
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::FadeAllStorage(FEngHud*, unsigned) { HUD_CELL_BODY(FEngHud::FadePresentationBody, 4); }
#undef HUD_CELL_BODY
// Find returns the held output pointer in ECX as well as the partial EAX reply.
#define HUD_FIND_BODY(body) \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "movl %%edx, %%ecx\n\taddl $8, %%esp\n\t" \
                 ".cfi_adjust_cfa_offset -8\n\tret $4" \
                 : : "i"(&body) : "eax", "ecx", "edx", "memory")
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::FindZoneTriggerStorage(FEngHud*, void**) { HUD_FIND_BODY(FEngHud::FindZoneTriggerBody); }
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::FindRaceOverMessageStorage(FEngHud*, void**) { HUD_FIND_BODY(FEngHud::FindRaceOverMessageBody); }
#undef HUD_FIND_BODY

unsigned __attribute__((noipa, force_align_arg_pointer))
FEngHud::ResourceStatusBody(FEngHud* self, unsigned) { return self->ResourceStatus(); }
unsigned __attribute__((noipa, force_align_arg_pointer))
FEngHud::StateByteBody(FEngHud* self, unsigned originalEax) { return (originalEax & 0xffffff00u) | self->StateByte(); }
unsigned __attribute__((noipa, force_align_arg_pointer))
FEngHud::SetStateByteBody(FEngHud* self, unsigned originalEax, volatile unsigned* incoming) {
    const unsigned char value = *reinterpret_cast<volatile unsigned char*>(incoming);
    self->SetStateByte(value);
    return (originalEax & 0xffffff00u) | value;
}
unsigned __attribute__((noipa, force_align_arg_pointer))
FEngHud::SetHasTurboBody(FEngHud* self, unsigned originalEax, volatile unsigned* incoming) {
    const unsigned char value = *reinterpret_cast<volatile unsigned char*>(incoming);
    self->SetHasTurbo(value);
    return (originalEax & 0xffffff00u) | value;
}
// These native byte operations preserve ECX, EDX and the untouched EAX bits.
#define HUD_BYTE_GET(body) \
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t" \
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %c0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t" \
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret" \
                 : : "i"(&body) : "eax", "memory")
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::ResourceStatusStorage(FEngHud*) { HUD_BYTE_GET(FEngHud::ResourceStatusBody); }
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::StateByteStorage(FEngHud*) { HUD_BYTE_GET(FEngHud::StateByteBody); }
#undef HUD_BYTE_GET
#define HUD_BYTE_SET(body) \
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t" \
                 "leal 12(%%esp), %%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %c0\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t" \
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t" \
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret $4" \
                 : : "i"(&body) : "eax", "memory")
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::SetStateByteStorage(FEngHud*, unsigned) { HUD_BYTE_SET(FEngHud::SetStateByteBody); }
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::SetHasTurboStorage(FEngHud*, unsigned) { HUD_BYTE_SET(FEngHud::SetHasTurboBody); }
#undef HUD_BYTE_SET
void NFS_THISCALL FEngHud::SetWideScreenModeStorage(FEngHud* self) { self->SetWideScreenMode(); }
unsigned NFS_THISCALL __attribute__((naked, noipa))
FEngHud::RefreshMiniMapItemsStorage(FEngHud*) {
    // The empty HUD path leaves incoming EAX untouched; the other path forwards
    // the complete ring-pointer reply with the same TC0 stack contract.
    asm volatile("movl 0x320(%%ecx), %%ecx\n\t"
                 "testl %%ecx, %%ecx\n\tjz 1f\n\t"
                 "jmp %c0\n\t1: ret"
                 : : "i"(&Minimap::ClearItemElementsStorage) : "memory");
}
}
NFS_BIND_CODE(0x00569570, nfs::frontend::FEngHud::FadeAllStorage);
NFS_DIAGNOSTIC_CODE(0x00569570, nfs::frontend::FEngHud::FadeAllStorage);
NFS_BIND_CODE(0x005695e0, nfs::frontend::FEngHud::SetStateByteStorage);
NFS_DIAGNOSTIC_CODE(0x005695e0, nfs::frontend::FEngHud::SetStateByteStorage);
NFS_BIND_CODE(0x00569600, nfs::frontend::FEngHud::StateByteStorage);
NFS_DIAGNOSTIC_CODE(0x00569600, nfs::frontend::FEngHud::StateByteStorage);
NFS_BIND_CODE(0x00569680, nfs::frontend::FEngHud::ResourceStatusStorage);
NFS_DIAGNOSTIC_CODE(0x00569680, nfs::frontend::FEngHud::ResourceStatusStorage);
NFS_BIND_CODE(0x005696c0, nfs::frontend::FEngHud::SetWideScreenModeStorage);
NFS_DIAGNOSTIC_CODE(0x005696c0, nfs::frontend::FEngHud::SetWideScreenModeStorage);
NFS_BIND_CODE(0x00579100, nfs::frontend::FEngHud::FindZoneTriggerStorage);
NFS_DIAGNOSTIC_CODE(0x00579100, nfs::frontend::FEngHud::FindZoneTriggerStorage);
NFS_BIND_CODE(0x00579120, nfs::frontend::FEngHud::FindRaceOverMessageStorage);
NFS_DIAGNOSTIC_CODE(0x00579120, nfs::frontend::FEngHud::FindRaceOverMessageStorage);
NFS_BIND_CODE(0x00595d30, nfs::frontend::FEngHud::RefreshMiniMapItemsStorage);
NFS_DIAGNOSTIC_CODE(0x00595d30, nfs::frontend::FEngHud::RefreshMiniMapItemsStorage);
NFS_BIND_CODE(0x005a0c40, nfs::frontend::FEngHud::SetHasTurboStorage);
NFS_DIAGNOSTIC_CODE(0x005a0c40, nfs::frontend::FEngHud::SetHasTurboStorage);
