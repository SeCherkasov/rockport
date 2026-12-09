#include "game/runtime/flow/launch_flags.h"
#include "game/sim/cinematic_storage.h"
#include "game/message/original_data/nis_pixelation_gate.h"
#include "game/nis/original_data/nis_road_noise_gate.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/world/weather/rain_settings_storage.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/runtime/frame_time_limit.h"
#include "game/sim/object_lists.h"
#include "game/file/archives/chunk_clear_gate.h"
#include "game/render/postprocess/motion_blur_permission.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/car/render/car_view_renderer.h"
#include "game/world/legacy/rain.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/audio/nis/nis_sound_service.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/camera/controllers/camera_cut_events.h"
#include "game/nis/nisactivity.h"
#include "game/anim/legacy/canimscene.h"
#include "game/camera/controllers/camera_overlay.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/audio/nis/nis_rev_manager.h"

#include <cstring>
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void** Table(void* object) { return *reinterpret_cast<void** volatile*>(object); }
template<class Fn> Fn* Entry(void** table, unsigned offset) {
    return reinterpret_cast<Fn*>(reinterpret_cast<void* volatile*>(table)[offset / 4]);
}
using Plain = void();
using Call = void NFS_THISCALL(void*);
using Query = void* NFS_THISCALL(void*);
using Time = long double NFS_THISCALL(void*);
using One = void NFS_THISCALL(void*, unsigned);
using Two = void NFS_THISCALL(void*, unsigned, unsigned);
using StopPlayback = void NFS_THISCALL(void*, unsigned, unsigned, unsigned);
using Allocate = void*(unsigned);
using AccountBlock = void(void*, unsigned);
using Hash = unsigned(const char*);
using Get = void*();
using GetModule = void*(unsigned);
using CreatePlayback = void*(void*, void*, unsigned, unsigned, unsigned);
using PostName = void NFS_THISCALL(void*, const char*);
using Pause = void NFS_THISCALL(void*, unsigned, unsigned, unsigned);
struct __attribute__((may_alias)) PlaybackTimer {
    unsigned char unknown00[0xc];
    float volatile elapsed;
    float volatile limit;
};
struct EventCredit {
    void* volatile block = nullptr;
    unsigned size = 0;
    volatile int stage = -1;
    volatile unsigned* argument = nullptr;
};
struct Phase {
    NISActivity* activity;
    EventCredit credit;
    volatile unsigned* dt = nullptr;
    bool result = false;
};
void ReleaseEvent(void* payload) {
    auto& op = *static_cast<Phase*>(payload);
    auto& credit = op.credit;
    if (credit.stage < 0) return;
    void* const block = credit.argument != nullptr
        ? reinterpret_cast<void*>(*credit.argument) : credit.block;
    credit.stage = -1;
    CodeAt<AccountBlock>(0x00627420u)(block, credit.size);
}
void* AllocateEvent(Phase& op, unsigned size, int stage) {
    op.credit.size = size;
    void* const block = CodeAt<Allocate>(0x00627400u)(size);
    op.credit.block = block;
    op.credit.stage = stage;
    return block;
}
float FloatWord(unsigned word) {
    float value;
    std::memcpy(&value, &word, sizeof(value));
    return value;
}
void SetTreatment(unsigned word) {
    void* const treatment = CodeAt<Get>(0x006dfaf0u)();
    if (treatment != nullptr) {
        CodeAt<Call>(0x0073de50u)(treatment);
        *reinterpret_cast<unsigned volatile*>(treatment) = word;
    }
}
}  // namespace

void NISActivity::LeavePlayback() {
    void* const face = &activity.activityInterface;
    // The callback table precedes publication of the new phase.
    void** const table = Table(face);
    sceneState = 7;
    Entry<Call>(table, 4)(face);
}

void NISActivity::UpdatePlaying(float dt) {
    unsigned word;
    std::memcpy(&word, &dt, sizeof(word));
    UpdatePlayingArgument(word);
}
void NISActivity::UpdatePlayingArgument(volatile unsigned& dtWord) {
    Phase op{this, {}, &dtWord};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& op = *static_cast<Phase*>(payload);
        auto& object = *op.activity;
        if (object.suppressPlayback != 0) *op.dt = 0;
        const unsigned incomingStep = *op.dt;
        const long double step = FloatWord(incomingStep);
        const float elapsedBefore = object.elapsed;
        object.elapsed = step + elapsedBefore;
        using ScreenFaded = unsigned char();
        if (CodeAt<ScreenFaded>(0x00569bb0u)() != 0) {
            void* event = AllocateEvent(op, 0xcu, 0);
            if (event != nullptr) CodeAt<One>(0x00621e80u)(event, 0x0161a918u);
            op.credit.stage = -1;
            event = AllocateEvent(op, 0x10u, 1);
            if (event != nullptr) CodeAt<Two>(0x006253d0u)(event, 0xbu, 0u);
            op.credit.stage = -1;
        }
        if (object.loadingScreenPending != 0) {
            object.loadingScreenPending = 0;
            void* const event = AllocateEvent(op, 8u, 2);
            if (event != nullptr) CodeAt<Call>(0x0062d450u)(event);
            op.credit.stage = -1;
        }
        auto* const timer = static_cast<PlaybackTimer*>(object.timer);
        if (timer != nullptr) {
            const float elapsed = timer->elapsed;
            const float limit = timer->limit;
            if (!(elapsed >= limit)) {
                const float step = FloatWord(*op.dt);
                timer->elapsed = static_cast<long double>(step) + timer->elapsed;
            } else {
                object.LeavePlayback();
            }
        } else {
            void* const scene = object.animation;
            bool playing = false;
            if (scene != nullptr) {
                volatile float length = Entry<Time>(Table(scene), 0x28)(scene);
                const long double now = Entry<Time>(Table(scene), 0x24)(scene);
                playing = !(now < length) || NFS_OBJ(iceManagerStorage, .field_28) > 0;
            }
            if (playing) {
                const unsigned char paused = static_cast<anim::CAnimScene*>(object.animation)->IsPaused();
                void* const again = object.animation;
                if (paused == 0) {
                    const unsigned step = *op.dt;
                    static_cast<anim::CAnimScene*>(again)->UpdateTime(step);
                    static_cast<anim::CAnimScene*>(object.animation)->UpdateCars(step);
                } else if (static_cast<anim::CAnimScene*>(again)->IsPaused()) {
                    static_cast<anim::CAnimScene*>(object.animation)->UpdateCars(0u);
                }
            } else {
                using Length = int(const char*);
                const char* const name = object.secondarySceneName;
                if (CodeAt<Length>(0x00460c50u)(name) > 0) {
                    op.credit.size = 0xcu;
                    void* const event = CodeAt<Allocate>(0x00627400u)(0xcu);
                    // Native reuses the incoming dt cell as this allocation credit.
                    *op.dt = reinterpret_cast<unsigned>(event);
                    op.credit.argument = op.dt;
                    op.credit.stage = 3;
                    if (event != nullptr) CodeAt<PostName>(0x0062f820u)(event, name);
                    op.credit.stage = -1;
                    object.sceneState = 6;
                } else {
                    object.LeavePlayback();
                }
            }
        }
        if (NFS_OBJ(iceManagerStorage, .field_28) <= 0 &&
            Global<volatile int>(NFS_AT(bss_009260A4)) != 0) {
            void* const face = &object.firstInterface;
            Entry<Call>(Table(face), 0x2c)(face);
        }
    }, ReleaseEvent, &op);
}

bool NISActivity::Skip() {
    Phase op{this, {}};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& op = *static_cast<Phase*>(payload);
        auto& object = *op.activity;
        if (NFS_OBJ(iceManagerStorage, .field_28) > 0) return;
        if (object.skipRequiresFlag != 0 && Global<volatile unsigned>(NFS_AT(retailSkipMovies)) == 0) return;
        if (object.sceneState != 5) return;
        const int kind = object.kind;
        if (kind == 1 || kind == 2) return;
        if (object.limitSkipTime != 0) {
            if (object.elapsed > object.skipTimeLimit) return;
            object.skippedEarly = 1;
        }
        void* const playback = object.playback;
        if (playback != nullptr) {
            const unsigned clock = Global<volatile unsigned>(::nfs::sim::CinematicClockAddress());
            void** const table = Table(playback);
            Entry<StopPlayback>(table, 0x4c)(playback, clock, 1u, 0u);
        }
        object.sceneState = 7;
        CodeAt<Plain>(0x0070e570u)();
        void* const module = CodeAt<GetModule>(0x006ff2d0u)(1u);
        if (module != nullptr) Entry<Call>(Table(module), 0x48)(module);
        camera::CameraCutEventStream::CompleteRemaining();
        void* const scene = object.animation;
        if (scene != nullptr) static_cast<anim::CAnimScene*>(scene)->SeekToEnd();
        void* const event = AllocateEvent(op, 0xcu, 0);
        if (event != nullptr) CodeAt<One>(0x0062c9a0u)(event, 0u);
        op.credit.stage = -1;
        op.result = true;
    }, ReleaseEvent, &op);
    return op.result;
}

void NISActivity::Begin() {
    Phase op{this, {}};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& op = *static_cast<Phase*>(payload);
        auto& object = *op.activity;
        CodeAt<Plain>(0x0050d280u)();
        const unsigned key = CodeAt<Hash>(0x00460bf0u)(Global<const char*>(NFS_AT(data_00901B20)));
        if (object.loadedScene == key) {
            auto& count = ::nfs::SceneVisibilityOverrideCountVolatile();
            count = count + 1u;
        }
        object.savedDoorState = static_cast<volatile unsigned&>(::nfs::runtime::FrameTimeLimitBits());
        static_cast<volatile unsigned&>(::nfs::runtime::FrameTimeLimitBits()) = 0x40e00000u;
        ::nfs::camera::NisStreamingCameraGate() = 0u;
        void* const previous = object.playback;
        object.unknown64 = 0;
        if (previous != nullptr) Entry<Call>(Table(previous), 4)(previous);
        CodeAt<Plain>(0x00659640u)();
        const unsigned clock = Global<volatile unsigned>(::nfs::sim::CinematicClockAddress());
        const unsigned animationKey = static_cast<volatile NISActivity&>(object).unknown398;
        void* const playback = CodeAt<CreatePlayback>(0x006459e0u)(
            reinterpret_cast<unsigned char*>(&object) + 0x10, &object.secondInterface,
            animationKey, clock, 0x3f800000u);
        void* const face = &object.firstInterface;
        void** const table = Table(face);
        object.playback = playback;
        object.sceneState = 5;
        Entry<Call>(table, 0x54)(face);
        audio::NISSoundService::FinishPlayback(NFS_OBJ(bss_00911FA8, .field_00));
        void* const revs = ::nfs::audio::CurrentNISRevManager();
        if (revs != nullptr) CodeAt<Call>(0x004b45b0u)(revs);
        static_cast<anim::CAnimScene*>(object.animation)->StartPlayback();
        if (static_cast<anim::CAnimScene*>(object.animation)->GetSceneKind() == 2) {
            car::CarViewRenderer::SetDriverModelMask(0);
            SetTreatment(1u);
            void* const event = AllocateEvent(op, 0x10u, 0);
            if (event != nullptr) CodeAt<Two>(0x006253d0u)(event, 4u, 1u);
            op.credit.stage = -1;
        }
        if (Global<volatile unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) return;
        void* const list = Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        void* const player = *reinterpret_cast<void** volatile*>(list);
        if (player == nullptr) return;
        void* const attached = Entry<Query>(Table(player), 0x38)(player);
        if (attached != nullptr) Entry<Call>(Table(attached), 4)(attached);
    }, ReleaseEvent, &op);
}

void NISActivity::Finish() {
    Phase op{this, {}};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& op = *static_cast<Phase*>(payload);
        auto& object = *op.activity;
        SetTreatment(0u);
        Global<volatile unsigned char>(NFS_AT(nisCarLightOverrideStorage)) = 0;
        camera::CameraOverlay::Hide();
        bool pause = false;
        const int kind = object.kind;
        if (kind == 1 && object.noPause == 0) {
            pause = true;
        } else if (kind == 4) {
            void* const event = AllocateEvent(op, 8u, 0);
            if (event != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
                ::nfs::message::QueuedEventHeader::BecomePlayerCar>(event);
            op.credit.stage = -1;
        } else if (kind == 2 && object.noPause == 0) {
            void* const event = AllocateEvent(op, 0xcu, 1);
            if (event != nullptr) CodeAt<One>(0x0062c9a0u)(event, 0u);
            op.credit.stage = -1;
        }
        ::nfs::render::NISMotionBlurPermission() = 1;
        Global<volatile unsigned char>(NFS_AT(nisPixelationEnableStorage)) = 0;
        car::CarViewRenderer::SetDriverModelMask(1);
        NFS_OBJ(nisRoadNoiseGate) = 0u;
        world::RainUpdatesEnabled() = object.savedRainUpdatesWord;
        world::Rain::SetIntensityOverrideBits(0);
        if (object.loadingScreenPending != 0) {
            object.loadingScreenPending = 0;
            ::nfs::frontend::ScreenPackageStack::PopAs<One>(NFS_OBJ(publishedFrontendController), 1u);
        }
        static_cast<volatile unsigned&>(::nfs::runtime::FrameTimeLimitBits()) = object.savedDoorState;
        world::SceneryGroupRegistry::EnableDoorGroup();
        void* const owner = Opaque(static_cast<void*>(&object));
        if (NFS_OBJ(iceManagerStorage, .field_28) > 0) {
            if (owner != nullptr) Entry<One>(Table(owner), 0)(owner, 1u);
        } else {
            object.activity.retirementRequested = 1;
            using Adopt = void NFS_THISCALL(void*, void*);
            CodeAt<Adopt>(0x006f3f10u)(&::nfs::sim::ActivityListStorage(), owner);
        }
        // The original continues these reads even after the deleting callback.
        const unsigned key = CodeAt<Hash>(0x00460bf0u)(Global<const char*>(NFS_AT(data_00901B20)));
        if (object.loadedScene == key) {
            auto& count = ::nfs::SceneVisibilityOverrideCountVolatile();
            count = count - 1u;
        }
        CodeAt<Plain>(0x0050d2f0u)();
        void* const revs = ::nfs::audio::CurrentNISRevManager();
        if (revs != nullptr) static_cast<audio::NISRevManager*>(revs)->Start321Reving();
        ::nfs::file::ChunkClearMaskLowByte() = 1;
        if (!pause) return;
        void* const engine = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        struct __attribute__((may_alias)) FrontendState { unsigned char unknown00[0x1968]; unsigned volatile menu; };
        if (static_cast<FrontendState*>(engine)->menu == 0) {
            void* const event = AllocateEvent(op, 0x10u, 2);
            if (event != nullptr) ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(event, 2u, reinterpret_cast<const char*>(NFS_AT(rdata_00893AB8)));
        } else {
            void* const event = AllocateEvent(op, 0x14u, 3);
            if (event != nullptr) CodeAt<Pause>(0x00623a90u)(event, 0u, 1u, 0u);
        }
        op.credit.stage = -1;
    }, ReleaseEvent, &op);
}
}  // namespace nfs::nis
