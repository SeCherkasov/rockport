#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/camera/controllers/camera_frame_update.h"
#include "game/render/scene/scene_view.h"
#include "game/world/streaming/track_streaming_prediction.h"
#include "game/world/roads/trackstreamer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::dead {
void* bFunkDoesServerExist(const char* text);
} // namespace nfs::dead

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* object) {
    return *reinterpret_cast<void***>(object);
}

// ---------------------------------------------------------------- 0x0047C880

constexpr auto kNameLookupDone = [] { return reinterpret_cast<unsigned>(&::nfs::camera::CameraServerLookupComplete()); };
constexpr auto kNameLookupResult = NFS_DATA_LOCATION(bss_00911028);
constexpr auto kTimestamp = NFS_DATA_LOCATION(data_008F82F8);
constexpr auto kLastTimestamp = NFS_DATA_LOCATION(bss_00911034);
constexpr auto kPauseOwnerB = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kCameraSource = [] { return ::nfs::sim::CinematicDirectorAddress(); };

constexpr auto kJr2Server = NFS_DATA_LOCATION(jr2ServerToken);   // "JR2Server"
constexpr auto kSpeedCam = NFS_DATA_LOCATION(rdata_00895064, 0x4);    // "SpeedCam"

// 0x004624D0 -- walks a zero-terminated string and answers 0 on every path.
using LookupFn = void*(const char* name);
// 0x004670B0 -- stdcall, one stack word (`ret 0x4`).
using SpeedCamFn = void NFS_STDCALL(const char* name);
struct CameraUpdateBinding;
struct CameraUpdateCallbacks {
    void* unk_00;
    void* unk_04;
    void NFS_THISCALL (*update)(CameraUpdateBinding*, unsigned);
};
struct __attribute__((may_alias)) CameraUpdateBinding {
    const CameraUpdateCallbacks* volatile callbacks;
    unsigned char unk_04[8];
    volatile int streamingFlag;
};
static_assert(__builtin_offsetof(CameraUpdateBinding, streamingFlag) == 0xc);

CameraUpdateBinding* BindingFromNode(void* node) {
    return ::nfs::Opaque(reinterpret_cast<CameraUpdateBinding*>(
        reinterpret_cast<unsigned>(node) - 4u));
}
// Slot +0x18 of the camera source's vtable, thiscall, no stack words. Answers
// a pointer to three floats.
using CameraVectorFn = const float* NFS_THISCALL(void*);

// Preserve the interleaved raw X words and x87 Y/Z copies. In particular,
// signalling NaNs in the raw words do not pass through the register stack.
struct StreamingPlacement {
    float first[3];
    float second[3];
    float third[3];
};
unsigned CopyStreamingPlacement(const void* source, StreamingPlacement& out) {
    unsigned gate;
    asm volatile(
        "flds 0x44(%[source])\n\tmovl 0x40(%[source]),%%eax\n\t"
        "flds 0x48(%[source])\n\tmovl %%eax,0(%[out])\n\t"
        "fxch %%st(1)\n\tfstps 4(%[out])\n\tfstps 8(%[out])\n\t"
        "movl 0x200(%[source]),%%eax\n\tflds 0x204(%[source])\n\t"
        "flds 0x208(%[source])\n\tmovl %%eax,12(%[out])\n\t"
        "fxch %%st(1)\n\tfstps 16(%[out])\n\tfstps 20(%[out])\n\t"
        "flds 0x54(%[source])\n\tflds 0x58(%[source])\n\t"
        "movl 0x50(%[source]),%%eax\n\tfxch %%st(1)\n\t"
        "movl %%eax,24(%[out])\n\t"
        "movl " NFS_ASM_AT(nisStreamingCameraGate, +0x0, 0x00911024) ",%%eax\n\t"
        "fstps 28(%[out])\n\tfstps 32(%[out])"
        : "=&a"(gate)
        : [source] "r"(source), [out] "r"(&out)
        : "memory", "st", "st(1)");
    return gate;
}
void CopyCameraSource(const float* source, float* out) {
    unsigned raw;
    asm volatile(
        "flds (%[source])\n\tfchs\n\tflds 4(%[source])\n\t"
        "movl 8(%[source]),%[raw]\n\tfxch %%st(1)\n\t"
        "movl %[raw],(%[out])\n\tfstps 4(%[out])\n\tfstps 8(%[out])"
        : [raw] "=&r"(raw)
        : [source] "r"(source), [out] "r"(out)
        : "memory", "st", "st(1)");
}
unsigned PublishStreamingPlacement(unsigned index, StreamingPlacement& placement,
                                   unsigned flag) {
    auto* const streamer = &::nfs::world::TrackStreamer::Current();
    world::PublishTrackStreamingMotion(streamer, index, placement.first,
                                      placement.second, placement.third, flag);
    // Native7238D0 holds this destination in EAX through RET14. Its existing
    // API is void; derive the witnessed reply without changing that contract.
    return reinterpret_cast<unsigned>(streamer) + 0xc0u + index * 0x64u;
}

} // namespace

// The body behind 0x00480C10's single call. It does four things in order:
// hands the argument to every live record in the table at 0x009195E0, runs two
// one-shot lookups by name, leaves at once if either of the two pause owners
// says so, and finally publishes two camera placements into 0x009AA9D0.
//
// The lazy lookup is worth spelling out because the branch behind it is dead
// in the image: 0x004624D0 walks the name and answers zero on every path, so
// 0x00911028 stays zero and the "SpeedCam" call below it never runs. It is
// reproduced because the original reproduces it, not because it does anything.
unsigned CameraFrameUpdater::UpdateBindings(unsigned tickWord) {
    auto* const views = ::nfs::render::SceneViewRegistry::Data();
    for (unsigned index = 0; index < ::nfs::render::SceneViewRegistry::Count; ++index) {
        auto* const record = ::nfs::Opaque(views + index);
        if (record == nullptr) {
            continue;
        }
        const volatile void* const head = &record->firstCameraMover;
        void* const node = record->firstCameraMover;
        if (node == head || node == nullptr) {
            continue;
        }
        CameraUpdateBinding* const owner = BindingFromNode(node);
        if (owner == nullptr) {
            continue;
        }
        owner->callbacks->update(owner, tickWord);
    }

    if (Global<int>(NFS_LOCATION_ADDRESS(kNameLookupDone)) == 0) {
        void* const result = ::nfs::Named<LookupFn>(&::nfs::dead::bFunkDoesServerExist)(
            reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kJr2Server)));
        // 47C8D3 publishes the lookup reply before 47C8D8 marks it complete.
        *reinterpret_cast<void* volatile*>(NFS_LOCATION_ADDRESS(kNameLookupResult)) = result;
        *reinterpret_cast<volatile int*>(NFS_LOCATION_ADDRESS(kNameLookupDone)) = 1;
    }

    if (Global<void*>(NFS_LOCATION_ADDRESS(kNameLookupResult)) != nullptr &&
        Global<void*>(reinterpret_cast<unsigned>(&views[1].camera)) != nullptr) {
        const int now = Global<int>(NFS_LOCATION_ADDRESS(kTimestamp));
        unsigned elapsed = static_cast<unsigned>(now) -
            Global<unsigned>(NFS_LOCATION_ADDRESS(kLastTimestamp));
        if (static_cast<int>(elapsed) < 0) elapsed = 0u - elapsed;
        if (static_cast<int>(elapsed) > 0x10) {
            Global<int>(NFS_LOCATION_ADDRESS(kLastTimestamp)) = now;
            ::nfs::CodeAt<SpeedCamFn>(0x004670b0u)(
                reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kSpeedCam)));
        }
    }

    void* const pauseA = ::nfs::attrib::GameplayManager::Current();
    if (pauseA != nullptr && At<unsigned char>(pauseA, 0x2b4) != 0) {
        return reinterpret_cast<unsigned>(pauseA);
    }
    void* const pauseB = Global<void*>(NFS_LOCATION_ADDRESS(kPauseOwnerB));
    if (pauseB != nullptr && At<unsigned char>(pauseB, 0x19a4) != 0) {
        return reinterpret_cast<unsigned>(pauseB);
    }

    unsigned reply = reinterpret_cast<unsigned>(pauseB);
    bool sinkReset = false;
    for (int index = 1; index <= 2; ++index) {
        auto* const record = ::nfs::Opaque(views) + index;
        const unsigned char active = record->enabled;
        // 47C96B writes AL only; EAX is still the preceding arm's reply.
        reply = (reply & 0xffffff00u) | active;
        if (active == 0) {
            continue;
        }
        const volatile void* const head = &record->firstCameraMover;
        void* const node = record->firstCameraMover;
        reply = reinterpret_cast<unsigned>(node);
        if (node == head || node == nullptr) {
            continue;
        }
        reply -= 4;
        if (reply == 0) {
            continue;
        }

        if (!sinkReset) {
            sinkReset = true;
            ::nfs::world::TrackStreamer::Current().ClearStreamingPositions();
        }

        StreamingPlacement placement;
        const unsigned cameraGate = CopyStreamingPlacement(
            record->camera, placement);
        if (cameraGate != 0) {
            void* const source = Global<void*>(NFS_LOCATION_ADDRESS(kCameraSource));
            if (source != nullptr) {
                const float* const vector =
                    reinterpret_cast<CameraVectorFn*>(VtableOf(source)[6])(source);
                CopyCameraSource(vector, placement.first);
            }
            // 47CA2D carries a raw word, without another FLD/FSTP conversion.
            unsigned carried;
            __builtin_memcpy(&carried, placement.second + 2, sizeof carried);
            ::nfs::StoreWord(placement.second, 0, 0);
            ::nfs::StoreWord(placement.second, 4, 0);
            ::nfs::StoreWord(placement.third, 0, 0);
            ::nfs::StoreWord(placement.third, 4, 0);
            ::nfs::StoreWord(placement.third, 8, carried);
        }

        // The list is read again here: the two calls above may have emptied
        // it. The original does not guard the read, and on an empty list it
        // reads +0x0C through a null pointer -- a zero proved by the branch
        // right above, so the barrier is what keeps the read where the
        // original has it.
        void* const again = record->firstCameraMover;
        CameraUpdateBinding* owner = nullptr;
        if (again != head && again != nullptr) {
            owner = BindingFromNode(again);
        }
        const bool flag = ::nfs::Opaque(owner)->streamingFlag == 1;

        reply = PublishStreamingPlacement(index == 2 ? 1u : 0u,
                                          placement, flag ? 1u : 0u);
    }
    return reply;
}

} // namespace nfs::camera

NFS_BIND_CODE(0x0047c880, nfs::camera::CameraFrameUpdater::UpdateBindings);
NFS_DIAGNOSTIC_CODE(0x0047c880, nfs::camera::CameraFrameUpdater::UpdateBindings);
