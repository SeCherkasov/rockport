#include "game/sim/cinematic_storage.h"
#include "game/message/sequencer/event_sequencer.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/sim/world.h"
#include "core/opaque.h"
#include "core/hook.h"

#include "game/memory/pools/fast_memory.h"
#include "game/sim/dispatcher.h"
#include "game/sim/random.h"
#include "game/sim/system.h"
#include "game/sim/system_publication.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
SimSystem* volatile& SharedSystem() {
    return SimSystemPublication();
}
struct FactoryArguments { unsigned words[4]; };
struct __attribute__((may_alias)) WorldControllerFactory {
    unsigned volatile kind;
    using Create = void*(FactoryArguments);
    Create* volatile create;
    WorldControllerFactory* volatile next;
};
static_assert(sizeof(WorldControllerFactory) == 12);

void* CreateController(WorldControllerFactory* factory,
                       const volatile WorldInitialization& arguments) {
    if (factory == nullptr) return nullptr;
    const unsigned kind = arguments.kind;
    do {
        if (factory->kind == kind) {
            // Only the first three native words are initialized. Existing
            // factories do not consume the fourth; retain its accepted zero.
            return factory->create(FactoryArguments{{0u, 0u, 0u, 0u}});
        }
        factory = factory->next;
    } while (factory != nullptr);
    return nullptr;
}
}  // namespace

struct SimulationWorld::Initialization {
    WorldInitialization& arguments;
    void* volatile dispatcher = nullptr;
    volatile int stage = -1;
};
unsigned SimulationWorld::UserMode() {
    return *reinterpret_cast<unsigned*>(NFS_AT(bss_00988E04));
}

unsigned SimulationWorld::Exists() {
    return SimSystemPublication() != nullptr ? 1u : 0u;
}

unsigned SimulationWorld::CurrentState() {
    static_assert(offsetof(SimSystem, mode) == 0x2c);
    auto* const system = SimSystemPublication();
    return system != nullptr ? static_cast<unsigned>(system->mode) : 0u;
}

void SimulationWorld::Construct(void* payload) {
    auto& operation = *static_cast<Initialization*>(payload);
    auto& incoming = static_cast<volatile WorldInitialization&>(operation.arguments);
    const unsigned frameBase = ::nfs::render::ReadRenderFrameStampVolatile();
    WordAt(NFS_AT(bss_00988DEC)) = 0u;
    WordAt(NFS_AT(bss_00988DE8)) = frameBase;
    WordAt(::nfs::sim::CinematicClockAddress()) = 0u;
    WordAt(NFS_AT(bss_009885D4)) = 0u;
    void* const dispatcher = memory::FastMem::Global().Allocate(
        sizeof(SimulationDispatcher), nullptr);
    operation.dispatcher = dispatcher;
    operation.stage = 0;
    if (dispatcher != nullptr) SimulationDispatcher::Initialize(dispatcher);
    const unsigned mode = incoming.mode;
    operation.stage = -1;
    WordAt(NFS_AT(bss_00988E04)) = mode;
    SimulationRandom::Shared().Reset();
    void* const storage = memory::FastMem::Global().Allocate(sizeof(SimSystem), nullptr);
    // Native construction reuses the caller's second argument as its cleanup
    // pointer. Keep that cell live until construction has completed.
    incoming.mode = reinterpret_cast<unsigned>(storage);
    operation.stage = 1;
    SimSystem* const system = storage != nullptr ? SimSystem::Construct(storage) : nullptr;
    auto* const factories = *reinterpret_cast<WorldControllerFactory* volatile*>(
        NFS_AT(bss_0092C668));
    operation.stage = -1;
    SharedSystem() = system;
    void* const controller = CreateController(factories, incoming);
    const unsigned clock = WordAt(::nfs::sim::CinematicClockAddress());
    // Allocation failure still reaches the original controller publication.
    static_cast<volatile SimSystem*>(Opaque(system))->controller = controller;
    message::EventSequencerRegistry::SetClockBits(clock);
}
void SimulationWorld::ReleaseUnpublished(void* payload) {
    auto& operation = *static_cast<Initialization*>(payload);
    const int stage = operation.stage;
    operation.stage = -1;
    void* const storage = stage == 0 ? operation.dispatcher
        : stage == 1 ? reinterpret_cast<void*>(
            static_cast<volatile WorldInitialization&>(operation.arguments).mode)
        : nullptr;
    if (storage != nullptr) memory::FastMem::Global().Free(storage,
        stage == 0 ? sizeof(SimulationDispatcher) : sizeof(SimSystem), nullptr);
}
void SimulationWorld::InitializeArguments(WorldInitialization& arguments) {
    Initialization operation{arguments};
    platform::RunWithRuntimeCleanup(Construct, ReleaseUnpublished, &operation);
}
void SimulationWorld::Initialize(unsigned kind, unsigned mode) {
    WorldInitialization arguments{kind, mode};
    InitializeArguments(arguments);
}
void SimulationWorld::Shutdown() {
    SimSystem* const system = SharedSystem();
    if (system != nullptr) {
        using Delete = void NFS_THISCALL(void*, unsigned);
        auto* const table = reinterpret_cast<Delete**>(system->vtable);
        table[0](system, 1u);
        SharedSystem() = nullptr;
    }
    SimulationRandom::Shared().Reset();
    SimulationDispatcher* const dispatcher = SimulationDispatcher::Current();
    if (dispatcher != nullptr) {
        dispatcher->Destroy();
        memory::FastMem::Global().Free(dispatcher, sizeof(SimulationDispatcher), nullptr);
    }
    WordAt(::nfs::sim::CinematicClockAddress()) = 0u;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006e8df0, nfs::sim::SimulationWorld::UserMode);
NFS_DIAGNOSTIC_CODE(0x006e8df0, nfs::sim::SimulationWorld::UserMode);

NFS_BIND_CODE(0x006e8d10, nfs::sim::SimulationWorld::Exists);
NFS_DIAGNOSTIC_CODE(0x006e8d10, nfs::sim::SimulationWorld::Exists);
NFS_BIND_CODE(0x006e8d20, nfs::sim::SimulationWorld::CurrentState);
NFS_DIAGNOSTIC_CODE(0x006e8d20, nfs::sim::SimulationWorld::CurrentState);
