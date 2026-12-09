#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/joy_input.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) { return *OpaqueAt<T>(address); }
using Query = unsigned NFS_THISCALL(const void*);
using Toggle = void NFS_THISCALL(void*, unsigned char);
using ResetReply = unsigned NFS_THISCALL(void*);
using Dispatch = unsigned NFS_THISCALL(void*, const void*, void*);
using Depth = int NFS_THISCALL(void*, unsigned char);
using RememberName = bool NFS_THISCALL(void*, unsigned, unsigned);

using Flush = void();
void** InputRing() { return reinterpret_cast<void**>(Global<JoyInput*>(NFS_ADDR(CurrentJoyInputSlot()))); }
void* ReadQueue(void** ring) { return *static_cast<void* volatile*>(ring); }
unsigned QueueReply(void* queue) { return CodeAt<Query>(0x00626dd0u)(queue); }
unsigned ResetQueue(void** ring, unsigned char enabled) {
    CodeAt<Toggle>(0x00644060u)(ReadQueue(ring), enabled);
    return CodeAt<ResetReply>(0x00642d70u)(ReadQueue(ring));
}
}

const char* ScreenPackageStack::OpenArguments::Name() const { return reinterpret_cast<const char*>(cells[0]); }
void* ScreenPackageStack::OpenArguments::Payload() const { return reinterpret_cast<void*>(cells[1]); }
void* ScreenPackageStack::OpenArguments::Extra() const { return reinterpret_cast<void*>(cells[2]); }
unsigned char ScreenPackageStack::OpenArguments::SuppressBackground() const {
    return *reinterpret_cast<volatile unsigned char*>(&cells[3]);
}
FEngine* ScreenPackageStack::CurrentEngine() const { return static_cast<const volatile ScreenPackageStack*>(this)->engine; }

ScreenPackageStack* ScreenPackageStack::Current() {
    return reinterpret_cast<ScreenPackageStack*>(Global<FEController*>(NFS_AT(publishedFrontendController)));
}

FEPackage* ScreenPackageStack::PushUncontrolledPackage(const char* name, unsigned char mode) {
    return CurrentEngine()->FindOrLoadLeaf(name, mode, nullptr);
}

unsigned char ScreenPackageStack::PopUncontrolledPackage(const char* name) {
    FEPackage* const package = FEPackageManager::Current()->FindPackage(name);
    return CurrentEngine()->UnloadPackage(package);
}

void ScreenPackageStack::RaiseBackground(const char* name, OpenArguments arguments, int mode) {
    if (mode != 6 || arguments.SuppressBackground() != 0) return;
    const int filed = Global<int>(NFS_ADDR(::nfs::frontend::ModalPackageDepthStorage()));
    if (filed > 0) return;
    auto* const names = reinterpret_cast<const char* volatile*>(NFS_AT(bss_0091CAE8));
    names[filed] = name;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::ModalPackageDepthStorage())) = static_cast<unsigned>(filed) + 1u;
    CodeAt<Flush>(0x0057d0f0u)();
    auto* const background = reinterpret_cast<const char*>(NFS_AT(rdata_0089CC28));
    if (!NameExists_516b50(this, background))
        CodeAt<Dispatch>(0x005bbb60u)(CurrentEngine(), background, nullptr);
}
void ScreenPackageStack::Remember(const char* name, void* payload) {
    void* const registry = FEPackageManager::Current();
    CodeAt<RememberName>(0x00585920u)(registry, reinterpret_cast<unsigned>(name),
                                     reinterpret_cast<unsigned>(payload));
}
unsigned ScreenPackageStack::ActivateInput(bool allowMissing) {
    void** const ring = InputRing();
    if (allowMissing && ring == nullptr) return 0;
    const unsigned firstReply = QueueReply(ReadQueue(ring));
    if (static_cast<unsigned char>(firstReply) != 0) return firstReply;
    void** const again = InputRing();
    const unsigned secondReply = QueueReply(ReadQueue(again));
    if (static_cast<unsigned char>(secondReply) != 0) return secondReply;
    return ResetQueue(again, 1);
}
unsigned ScreenPackageStack::DeactivateInput() {
    void** const ring = InputRing();
    const unsigned reply = QueueReply(ReadQueue(ring));
    if (static_cast<unsigned char>(reply) == 0) return reply;
    return ResetQueue(InputRing(), 0);
}
FEPackage* ScreenPackageStack::FindPackage(const ScreenPackageStack* stack, const char* name) {
    if (name == nullptr) return nullptr;

    const volatile char* end = name;
    while (*end != '\0') ++end;
    if (end == name) return nullptr;

    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        return FEPackageManager::Current()->FindPackage(name);
    }
    if (auto* const package = stack->CurrentEngine()->activePackages.FindByName(name)) {
        return package;
    }
    return stack->CurrentEngine()->FindIdlePackage(name);
}

FEPackage* ScreenPackageStack::FindCurrentPackage(const char* name) {
    return FindPackage(Current(), name);
}

unsigned ScreenEventQueue::QueueForPackage(const ScreenPackageStack* stack, void* key,
                                           FEPackage* package, int command, int extra) {
    FEngine* const engine = static_cast<const volatile ScreenPackageStack*>(stack)->engine;
    return engine->QueueMessage(key, nullptr, package,
                                reinterpret_cast<void*>(static_cast<unsigned>(command)),
                                reinterpret_cast<void*>(static_cast<unsigned>(extra)));
}

unsigned ScreenEventQueue::QueueForName(const ScreenPackageStack* stack, void* key,
                                        const char* name, int command, int extra) {
    if (name != nullptr) {
        auto* const package = ScreenPackageStack::FindPackage(stack, name);
        return package == nullptr ? 0u : QueueForPackage(stack, key, package, command, extra);
    }

    const unsigned listAddress =
        reinterpret_cast<unsigned>(static_cast<const volatile ScreenPackageStack*>(stack)->engine) +
        offsetof(FEngine, activePackages);
    if (listAddress == 0) return 0u;

    auto* package = reinterpret_cast<const volatile FEPackageList*>(listAddress)->head;
    unsigned reply = listAddress;
    while (package != nullptr) {
        reply = QueueForPackage(stack, key, package, command, 0);
        package = static_cast<volatile FEPackage*>(package)->next;
    }
    return reply;
}

unsigned ScreenEventQueue::QueueWithDefaultCommand(const ScreenPackageStack* stack, void* key,
                                                  const char* name, int command) {
    return QueueForName(stack, key, name, command == 0 ? -4 : command, 0xff);
}

unsigned ScreenPackageStack::OpenBorrowed(OpenKind kind, OpenArguments arguments) {
    const int mode = Global<int>(NFS_AT(publishedGameFlow, 0x20));
    const char* const name = arguments.Name();
    RaiseBackground(name, arguments, mode);
    void* const payload = arguments.Payload();
    Remember(name, payload);
    void* const extra = arguments.Extra();
    FEngine* const heldEngine = CurrentEngine();
    if (kind == OpenKind::Push)
        CodeAt<Dispatch>(0x005bbb60u)(heldEngine, name, extra);
    else
        CodeAt<Dispatch>(0x005bbb40u)(heldEngine, name, extra);
    return ActivateInput(kind == OpenKind::Switch);
}
unsigned ScreenPackageStack::PopBorrowed(volatile unsigned* count) {
    const int depth = CodeAt<Depth>(0x005b0c30u)(CurrentEngine(), 0x64);
    int wanted = static_cast<int>(*count);
    if (wanted <= 0 || wanted > depth) wanted = depth;
    while (wanted > 0) {
        CurrentEngine()->QueuePackagePop();
        --wanted;
    }
    const int remaining = CodeAt<Depth>(0x005b0c30u)(CurrentEngine(), 0x64);
    if (remaining > 0) return static_cast<unsigned>(remaining);
    if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) == 6) {
        const int filed = Global<int>(NFS_ADDR(::nfs::frontend::ModalPackageDepthStorage()));
        if (filed > 0) Global<int>(NFS_ADDR(::nfs::frontend::ModalPackageDepthStorage())) = filed - 1;
    }
    return DeactivateInput();
}
unsigned ScreenPackageStack::Pop(int count) {
    volatile unsigned cell = static_cast<unsigned>(count);
    return PopBorrowed(&cell);
}
namespace screen_stack_entries {

FEPackage* NFS_THISCALL PushUncontrolled(void* self, const char* name, unsigned mode) {
    return static_cast<ScreenPackageStack*>(self)->PushUncontrolledPackage(
        name, static_cast<unsigned char>(mode));
}

unsigned char NFS_THISCALL PopUncontrolled(void* self, const char* name) {
    return static_cast<ScreenPackageStack*>(self)->PopUncontrolledPackage(name);
}

}  // namespace screen_stack_entries
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00516990, nfs::frontend::screen_stack_entries::PushUncontrolled);
NFS_DIAGNOSTIC_CODE(0x00516990, nfs::frontend::screen_stack_entries::PushUncontrolled);
NFS_BIND_CODE(0x005169b0, nfs::frontend::screen_stack_entries::PopUncontrolled);
NFS_DIAGNOSTIC_CODE(0x005169b0, nfs::frontend::screen_stack_entries::PopUncontrolled);
