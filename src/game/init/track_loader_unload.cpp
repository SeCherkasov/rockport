#include "game/net/sessions/online_manager_storage.h"
#include "game/init/original_data/track_transition_slot.h"
#include "game/init/original_data/split_record_addresses.h"
#include "game/runtime/flow/manager.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/math/scalar/random_state.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/race/session/session_race_settings.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/world/spatial/spacenode.h"
#include "game/init/track_loader.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/input/replay/joylog_buffer.h"
#include "game/input/replay/replay_runtime_slots.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/world/world.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/render/scene/frame_renderer.h"
#include "game/render/scene/sky_environment.h"
#include "game/render/lighting/sun_resources.h"
#include "game/memory/stomper.h"
#include "game/sim/world.h"
#include "game/thread/timers.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/manager/manager.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int CloseSound_4d0a40();
using CloseSound_4d0a40Fn = int();
}  // namespace nfs::audio
namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}  // namespace nfs::file
namespace nfs::frontend {
void* NFS_THISCALL PostZero_516a20(void* self);
using PostZero_516a20Fn = void* NFS_THISCALL(void* self);
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL EAXSound_StopSND11(void*);
}  // namespace nfs::audio
namespace nfs::file {
void Drain_65e930();
}  // namespace nfs::file
namespace nfs::frontend {
void NFS_THISCALL EasterEggs_ClearNonPersistent(void* self);
}  // namespace nfs::frontend
namespace nfs::sweep19 {
void CloseWorldModels();
}  // namespace nfs::sweep19
namespace nfs::world {
void NFS_THISCALL CarLoader_UnloadEverything(void* self);
}  // namespace nfs::world


namespace nfs::init {
namespace {
using AliasedWord = unsigned __attribute__((may_alias));
inline volatile unsigned& Word(unsigned address) {
    return *reinterpret_cast<volatile AliasedWord*>(address);
}
using Cdecl0Fn = void();
// Native providers remain separate owners.
using This0Fn = void NFS_THISCALL(void* self);
// 0x00516A20, 0x0073DE50 and 0x00722B30 answer in eax; the named
// seats drop it.
using This516a20Fn = void* NFS_THISCALL(void* self);
using This1Fn = void NFS_THISCALL(void* self, unsigned first);
using ThisFlagFn = unsigned char NFS_THISCALL(void* self);
using MakeFn = void*();

}  // namespace

void TrackLoader::ReleaseWorldResources() {
    Word(NFS_AT(publishedGameFlow, 0x20)) = 7u;
    ::nfs::audio::SoundChannelFlags::Apply(
        0u, 0, reinterpret_cast<void*>(NFS_AT(trackLoaderUnloadQueueTag)));

    ::nfs::frontend::ScreenPackageStack::PopAs<This1Fn>((*reinterpret_cast<__typeof__(::nfs::copy::publishedFrontendController)*>(NFS_AT(publishedFrontendController))), 0u);
    ::nfs::Named<::nfs::frontend::PostZero_516a20Fn>(&::nfs::frontend::PostZero_516a20)((*reinterpret_cast<__typeof__(::nfs::copy::publishedFrontendController)*>(NFS_AT(publishedFrontendController))));

    void* const world = reinterpret_cast<void*>(Word(NFS_AT(bss_00911FA8)));
    Word(NFS_AT(bss_00925884)) = 0u;
    Word(NFS_AT(bss_00925888)) = 0u;
    ::nfs::Named<This0Fn>(&::nfs::audio::EAXSound_StopSND11)(world);

    (&::nfs::anim::WorldAnimationPlayer())->Kill(1u, 0u);

    ::nfs::world::SpaceNode::ServiceDeferredDeletes();
    ::nfs::world::SpaceNode::ServiceDeferredDeletes();

    void* const made = CodeAt<MakeFn>(0x006dfaf0u)();
    ::nfs::CodeAt<This516a20Fn>(0x0073de50u)(made);
    Word(reinterpret_cast<unsigned>(made)) = 2u;

    ::nfs::CodeAt<Cdecl0Fn>(0x006c39d0u)();

    if (::nfs::CodeAt<ThisFlagFn>(0x00735620u)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))) !=
        0) {
        reinterpret_cast<::nfs::net::OnlineManager*>(NFS_AT(onlineManagerStorage))->CompleteRace(1);
    }

    ::nfs::sim::SimulationWorld::Shutdown();
    ::nfs::CodeAt<Cdecl0Fn>(0x004b15a0u)();

    void* const owned = reinterpret_cast<void*>(Word(NFS_AT(activeWorldInstance)));
    if (owned != nullptr) {
        ::nfs::world::World::Destroy(owned);
        ::nfs::memory::runtime::Release(owned);
    }
}

void TrackLoader::ClearWorldResources() {
    Word(NFS_AT(activeWorldInstance)) = 0u;
    ::nfs::world::CarLoader_UnloadEverything(reinterpret_cast<void*>(NFS_AT(carLoaderStorage)));

    frontend::FEManager::Current()->Update();

    ::nfs::render::FrameRenderer::RenderFrame();
    ::nfs::Named<Cdecl0Fn>(&::nfs::sweep19::CloseWorldModels)();
    ::nfs::render::SunResources::ClearTextures();
    ::nfs::render::SkyEnvironment::Reset();
    ::nfs::world::TrackPathManager::Get().ClearBarrierFlags();

    auto& sections = world::VisibleSectionManager::Shared();
    ::nfs::FillWords(::nfs::OpaqueAt<void>(reinterpret_cast<unsigned>(sections.field_6430)),
                     0u, 0x100u);

    ::nfs::world::SceneryGroupRegistry::DisableAll();
    ::nfs::Named<::nfs::audio::CloseSound_4d0a40Fn>(&::nfs::audio::CloseSound_4d0a40)();
    CodeAt<Cdecl0Fn>(0x00768b90u)();
    memory::SlotPoolManager::Current().ReclaimExpandedBlocks();
}

// Drain outstanding work before reopening the replay checkpoint. Only the last
// provider's physical EAX survives the native tail; no bool normalization occurs.
unsigned TrackLoader::FinishUnload() {
    for (;;) {
        if (Word(NFS_AT(bss_00925928)) != 0) {
            ::nfs::thread::ServiceTimers();
            ::nfs::file::Drain_65e930();
        }
        if (Word(NFS_AT(bss_00925928)) == 0) break;
        ::nfs::file::THREAD_yield(8u);
    }
    unsigned reply = 1u;
    const volatile unsigned& playbackState = replay::PlaybackState();
    const unsigned playback = playbackState;
    volatile unsigned& randomSeed = ::nfs::math::RandomSeed();
    unsigned stream = randomSeed;
    Word(NFS_AT(bss_00926064)) = 0u;
    if (playback != 0) {
        using GetRecordedData = unsigned(unsigned, unsigned);
        stream = ::nfs::CodeAt<GetRecordedData>(0x00660100u)(0x20u, 0xau);
        reply = stream;
    }
    const volatile unsigned& captureState = replay::CaptureState();
    if (captureState != 0) {
        replay::JoylogBuffer* volatile& capture = replay::CaptureBuffer();
        reply = static_cast<unsigned>(::nfs::replay::JoylogBuffer::AddData(
            capture, stream, 0x20, 0xau));
    }
    // 661979 samples this BYTE before 66197F publishes the held stream.
    const volatile auto& settings = race::SessionRaceSettings::Current();
    const unsigned char mode = settings.unk_10;
    randomSeed = stream;
    if (mode == 0 && settings.unk_11 == 0) {
        ::nfs::memory::RestoreStomper();
        // The existing provider has a void C++ declaration. Preserve its full
        // physical reply without inferring a new semantic return type.
        asm volatile("mov %[owner], %%ecx\n\tcall %P[clear]"
            : "=a"(reply)
            : [owner] "i"(::nfs::frontend::kEasterEggStateOperand),
              [clear] "i"(&::nfs::frontend::EasterEggs_ClearNonPersistent)
            : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
    return reply;
}

// Keep the native saved-register homes at original S-4/S-8, and the temporary
// EDI home at S-12 only during renderer/resource cleanup. Each helper completely
// unwinds before the corresponding late POP. There is no native EH frame.
unsigned TrackLoader::Unload() {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-12\n\t"
        "xor %%ebx,%%ebx\n\tcall %P[release]\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi,-16\n\t"
        "call %P[clear]\n\tpop %%edi\n\t.cfi_restore %%edi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "call %P[finish]\n\tpop %%esi\n\t.cfi_restore %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl $0,%c[idle]\n\tpop %%ebx\n\t.cfi_restore %%ebx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [release] "i"(&TrackLoader::ReleaseWorldResources),
            [clear] "i"(&TrackLoader::ClearWorldResources),
            [finish] "i"(&TrackLoader::FinishUnload),
            [idle] "i"(NFS_AT(trackLoadTransitionFlag))
        : "memory", "cc");
}
}  // namespace nfs::init

NFS_BIND_CODE(0x006617e0, nfs::init::TrackLoader::Unload);
NFS_DIAGNOSTIC_CODE(0x006617e0, nfs::init::TrackLoader::Unload);
