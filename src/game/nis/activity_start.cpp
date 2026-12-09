#include "game/world/original_data/owned_record_names.h"
#include "core/original_data/shared/intro_scene_gate.h"
#include "game/nis/blacklist_intro_nis_name.h"
#include "game/time/published_clock_ticks.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/message/events/event_record_storage.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/memory/runtime_memory.h"
#include "game/nis/nisactivity.h"
#include "game/anim/world_scene/animation_origin.h"

#include "core/original.h"
#include "game/frontend/loading/events.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/world/collision/wcollisionmgr.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/world/original_data/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::anim {
void* NFS_THISCALL CAnimCandidateData_GetClosestMarker(void*, unsigned, const float*, int*, float*, int);
}
namespace nfs::array { void NIS_NukeSmackablesWithinRange(const float*, float); }
namespace nfs::math { int NFS_THISCALL PickBestAlignedLink_47ef70(void*, unsigned, const float*); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::message { void* NFS_THISCALL Construct_62f820(void*, const char*); }
namespace nfs::str {
int CompareNoCaseN(const char*, const char*, int);
unsigned Hash(const char*);
}
namespace nfs::sweep06 { void Shuffle_45ecf0(void*, void*, void*); }

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
struct __attribute__((may_alias)) SceneMarker {
    unsigned char unknown00[0x10];
    union { float position[3]; unsigned volatile positionWords[3]; };
    unsigned unknown1c;
    unsigned short volatile heading;
};
static_assert(offsetof(SceneMarker, heading) == 0x20);
struct SceneStart {
    NISActivity* object;
    const volatile unsigned* kind;
    const char* name;
    volatile int* track;
    const volatile unsigned* ready;
    void* volatile allocated = nullptr;
    volatile int stage = -1;
};
using ReleaseBlock = void(void*, unsigned);
using CreateScene = void* NFS_THISCALL(void*, unsigned, int, const void*, const void*);
using StringLength = int(const char*);
using SceneCops = int NFS_THISCALL(void*, unsigned);
using SoundState = void* NFS_THISCALL(void*, unsigned, unsigned);
using FindScenery = void*(unsigned);
using AliasWord = unsigned __attribute__((may_alias));

void ReleaseStartAllocation(void* payload) {
    auto& op = *static_cast<SceneStart*>(payload);
    const int stage = op.stage;
    if (stage < 0) return;
    void* const block = op.allocated;
    op.stage = -1;
    if (stage == 1) {
        ::nfs::memory::runtime::Release(block);
    } else {
        const unsigned size = stage == 0 ? 8u : stage == 2 ? 0x10u : 0xcu;
        CodeAt<ReleaseBlock>(0x00627420u)(block, size);
    }
}
void* AllocateStartEvent(SceneStart& op, unsigned size, int stage) {
    void* const event = memory::BumpAllocate(size);
    op.allocated = event;
    op.stage = stage;
    return event;
}
bool NameMatches(const char* name, unsigned text, int limit) {
    return str::CompareNoCaseN(name, reinterpret_cast<const char*>(text), limit) == 0;
}
}  // namespace

void NISActivity::Start(int kind, const char* name, int track, unsigned char ready) {
    unsigned kindWord = static_cast<unsigned>(kind);
    unsigned readyWord = ready;
    StartArguments(kindWord, name, track, readyWord);
}
void NISActivity::StartArguments(const volatile unsigned& kindWord, const char* name,
                                  volatile int& track, const volatile unsigned& readyWord) {
    SceneStart op{this, &kindWord, name, &track, &readyWord};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& op = *static_cast<SceneStart*>(payload);
        auto& object = *op.object;
        const long double ticks = Global<volatile int>(NFS_AT(publishedWallClockTicks));
        const long double scaledTime = ticks * Global<volatile float>(NFS_AT(sharedQuarterMillisecond));
        asm volatile("" :: "t"(scaledTime) : "memory");
        const int initialKind = static_cast<int>(*op.kind);
        object.loadAfterTime = static_cast<float>(scaledTime);
        object.kind = initialKind;
        object.loadedScene = str::Hash(op.name);
        if (NameMatches(op.name, reinterpret_cast<unsigned>(::nfs::nis::BlacklistIntroNisName()), 10) ||
            NameMatches(op.name, NFS_AT(rdata_00898A64), 10) ||
            NameMatches(op.name, NFS_AT(rdata_00898A7C), 10) ||
            NameMatches(op.name, NFS_AT(rdata_008B06DC), 9)) object.skipRequiresFlag = 1;
        if (NameMatches(op.name, NFS_AT(rdata_00898A64), 10)) object.unknown3e6 = 1;
        if (NameMatches(op.name, reinterpret_cast<unsigned>(::nfs::nis::BlacklistIntroNisName()), 10)) object.unknown3e7 = 1;
        if (NameMatches(op.name, reinterpret_cast<unsigned>(::nfs::nis::BlacklistIntroNisName()), 10) ||
            NameMatches(op.name, NFS_AT(rdata_00898A7C), 10) ||
            NameMatches(op.name, NFS_AT(rdata_008B06DC), 9)) object.unknown3e5 = 1;

        const bool busy = ::nfs::IntroSceneGate() != 0 ||
                          Global<volatile int>(NFS_AT(bss_00988E04)) == 1;
        if ((Global<volatile int>(NFS_AT(bss_00982BA0)) != 0 && initialKind == 1) || busy) {
            object.sceneState = 7;
            return;
        }
        if (Global<volatile unsigned char>(NFS_AT(data_00901B28)) == 0 && initialKind == 4 &&
            Global<volatile int>(NFS_AT(iceManagerStorage, 0x28)) <= 0) {
            object.sceneState = 7;
            return;
        }

        int matched = -1;
        float score = 75.0f;
        const long double turns = static_cast<long double>(
            Global<volatile float>(reinterpret_cast<unsigned>(&object.field_310))) *
            Global<volatile float>(NFS_AT(rdata_008AB248));
        const int heading = math::IntegerConversion::ToInt32(turns) / 360;
        const unsigned sceneKey = object.loadedScene;
        auto* const marker = static_cast<SceneMarker*>(anim::CAnimCandidateData_GetClosestMarker(
            ::nfs::anim::SceneChunk37070(), sceneKey, object.renderPosition, &matched, &score, heading));
        if (marker != nullptr) {
            const unsigned markerHeading = marker->heading;
            float* const position = marker->position;
            object.SetStartLocationInRenderCoords(position, markerHeading);
            if (Global<volatile int>(NFS_AT(iceManagerStorage, 0x28)) <= 0) {
                if (*op.kind == 1u) {
                    union { float values[3]; unsigned words[3]; } point;
                    const unsigned z = marker->positionWords[2];
                    const long double negativeY = -static_cast<long double>(
                        Global<volatile float>(reinterpret_cast<unsigned>(position + 1)));
                    // FCHS precedes the raw X capture; only the point store rounds.
                    asm volatile("" :: "t"(negativeY) : "memory");
                    const unsigned x = marker->positionWords[0];
                    point.values[0] = static_cast<float>(negativeY);
                    point.words[1] = z;
                    point.words[2] = x;
                    float height = 0.0f;
                    if (world::WCollisionMgr::HeightAtPoint(point.values, &height, nullptr) != 0) {
                        const unsigned heightWord = *reinterpret_cast<volatile AliasWord*>(&height);
                        const unsigned nextHeading = marker->heading;
                        marker->positionWords[2] = heightWord;
                        object.SetStartLocationInRenderCoords(position, nextHeading);
                        array::NIS_NukeSmackablesWithinRange(object.startPosition, 10.0f);
                    }
                }
                alignas(16) float product[16], spin[16], shift[16];
                anim::AnimationOrigin::GetInitialMatrices(spin, shift, 1u);
                sweep06::Shuffle_45ecf0(product, shift, spin);
                const unsigned key = str::Hash(op.name);
                *op.track = math::PickBestAlignedLink_47ef70(
                    reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), key, product);
                if (*op.kind == 4u) {
                    if (!(score < Global<volatile float>(NFS_AT(rdata_008B02F4)))) {
                        object.sceneState = 7;
                        return;
                    }
                    void* const event = AllocateStartEvent(op, 8u, 0);
                    if (event != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
                        ::nfs::message::QueuedEventHeader::BecomeAiCar>(event);
                    op.stage = -1;
                    object.sceneState = 5;
                    void* const allocated = ::nfs::memory::runtime::Allocate(0xa0u);
                    op.allocated = allocated;
                    op.stage = 1;
                    if (allocated != nullptr) {
                        const int selectedTrack = *op.track;
                        const unsigned key = str::Hash(op.name);
                        object.scene = CodeAt<CreateScene>(0x006ef2c0u)(allocated, key, selectedTrack, spin, product);
                    } else object.scene = nullptr;
                    op.stage = -1;
                    return;
                }
            }
        }

        object.ready = *reinterpret_cast<const volatile unsigned char*>(op.ready);
        if (Global<volatile int>(NFS_AT(iceManagerStorage, 0x28)) > 0) object.noPause = 1;
        const char* const movie = object.sceneName;
        Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 0;
        ::nfs::camera::NisStreamingCameraGate() = 1;
        const bool hasMovie = CodeAt<StringLength>(0x00460c50u)(movie) > 0;
        if (op.name != nullptr) {
            const unsigned sceneKey = object.loadedScene;
            const int cops = CodeAt<SceneCops>(0x006ea1c0u)(::nfs::anim::SceneChunk37070(), sceneKey);
            object.SpawnCopSet(cops);
            const int currentKind = object.kind;
            if ((currentKind == 1 || currentKind == 2) && !hasMovie) {
                object.loadingScreenPending = 1;
                void* const event = AllocateStartEvent(op, 0x10u, 2);
                if (event != nullptr) CodeAt<SoundState>(0x006253d0u)(event, 0xbu, 1u);
                op.stage = -1;
            }
            void* const fade = AllocateStartEvent(op, 0xcu, 3);
            if (fade != nullptr) frontend::FadeScreenEvent::Construct(fade, 0);
            op.stage = -1;
            const unsigned key = nfs::HashString(op.name);
            const int selectedTrack = *op.track;
            object.animationKey = key;
            object.cameraTrack = static_cast<unsigned>(selectedTrack);
        }
        if (hasMovie) {
            object.loadingScreenPending = 1;
            void* const event = AllocateStartEvent(op, 0xcu, 4);
            if (event != nullptr) message::Construct_62f820(event, movie);
            op.stage = -1;
            object.sceneState = 4;
        } else {
            object.sceneState = 1;
            object.UpdatePreloading();
        }
        const char* const door = reinterpret_cast<const char*>(NFS_AT(doorSceneryGroupName));
        if (CodeAt<FindScenery>(0x00728c60u)(str::Hash(door)) != nullptr) {
            world::SceneryGroupRegistry::Disable(str::Hash(door));
        }
    }, ReleaseStartAllocation, &op);
}
}  // namespace nfs::nis
