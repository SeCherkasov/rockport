#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/controllers/world_controller.h"
#include "game/anim/channels/channel_interfaces.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
namespace nfs::anim {
int FindNameByHash_448f20(unsigned, void**, int*);
namespace {
using FreeBlock = void(void*, unsigned);
using ReleaseChannel = void NFS_THISCALL(void*, void*);
struct Lifetime { CWorldAnimCtrl* controller; volatile int stage; };
void Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) { state.stage = -1; state.controller->ReleaseStorage(); }
}
}
void CWorldAnimCtrl::ResetPlayback() {
    channels[0] = nullptr; channels[1] = nullptr; channels[2] = nullptr; channels[3] = nullptr;
    flags = 0; firstFrame = 0; lastFrame = 0; unknown54 = 0; unknown58 = 0;
    speedWord = 0x3f800000u; lengthWord = 0; cursorWord = 0; firstBlendSpanWord = 0; secondBlendSpanWord = 0; channelReady = 0;
    secondBlendTimeWord = 0; firstBlendTimeWord = 0; directionState = 0; playbackState = 0; unknown0c = 0;
    frameRateWord = 0x3f800000u;
}
CWorldAnimCtrl* CWorldAnimCtrl::Initialize() {
    poseSource = nullptr; samples = nullptr; matrixCount = 0; matrices = nullptr; unknown30 = 0;
    ResetPlayback();
    return this;
}
void CWorldAnimCtrl::ReleaseStorage(void* capturedSamples) {
    poseSource = nullptr;
    if (capturedSamples != nullptr) { ::nfs::memory::runtime::Release(capturedSamples); samples = nullptr; }
    void* const block = matrices;
    matrixCount = 0;
    if (block != nullptr) {
        auto* const release = ::nfs::anim::ReadAnimationReleaser<FreeBlock, true>();
        release(block, 0x40u); matrices = nullptr;
    }
    unknown30 = 0;
}
void CWorldAnimCtrl::ReleaseStorage() { void* const captured = samples; ReleaseStorage(captured); }
void CWorldAnimCtrl::Cleanup() {
    ReleaseStorage();
    for (unsigned index = 0; index != 4; ++index) {
        void* const held = channels[index];
        if (held != nullptr) {
            void* const manager = ::nfs::anim::ReadCurrentAnimationChannelManagerVolatile();
            void* const table = *reinterpret_cast<void* volatile*>(manager);
            auto* const release = *reinterpret_cast<ReleaseChannel* volatile*>(reinterpret_cast<unsigned>(table) + 0x2cu);
            release(manager, held); channels[index] = nullptr;
        }
    }
}
void CWorldAnimCtrl::Purge() { Cleanup(); ResetPlayback(); }
void CWorldAnimCtrl::Destroy() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        state.stage = 0;
        state.controller->Purge();
        void* const captured = state.controller->samples;
        state.stage = -1;
        state.controller->ReleaseStorage(captured);
    }, Unwind, &lifetime);
}
int CWorldAnimCtrl::AcquireChannel(unsigned hash, unsigned index) {
    const volatile unsigned words[] = {hash, index};
    return AcquireChannelArguments(words);
}
int CWorldAnimCtrl::AcquireChannelArguments(const volatile unsigned* words) {
    const unsigned hash = words[0];
    void* owner = nullptr; int index = 0;
    if (Named<int(unsigned, void**, int*)>(&FindNameByHash_448f20)(hash, &owner, &index) == 0) return 0;
    void* const channel = static_cast<AnimationChannelBank*>(owner)->GetInterface(static_cast<unsigned>(index));
    const unsigned slot = words[1];
    AttachChannel(channel, slot);
    channelReady = 1;
    return 1;
}
}  // namespace nfs::anim
