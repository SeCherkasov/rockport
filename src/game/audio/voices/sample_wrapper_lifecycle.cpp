#include "game/audio/voices/sample_wrapper_detail.h"
#include "platform/runtime_cleanup.h"
namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int RegisterUnderMutex(void*);
void NFS_THISCALL RemoveAll_4c96b0(void*);
}
namespace nfs::memory { void NFS_THISCALL Release_45f2e0(void*, void*); }
namespace nfs::audio {
using namespace sampledetail;
namespace {
void ReleaseVoice(void* handle) {
    if (handle == nullptr) return;
    void* const inner = reinterpret_cast<void*>(Word(handle));
    if (inner != nullptr) Guarded_831782(inner);
    RegisterUnderMutex(handle);
}
void Unregister(SampleWrapper* self, unsigned kind) {
    using Remove = void NFS_THISCALL(void*, void*, unsigned);
    CodeAt<Remove>(0x004c6e00)(SampleRegistries(), self, kind);
}
struct Destruction { SampleWrapper* self; volatile bool active; };
void DestroyBody(void* payload) {
    auto& frame = *static_cast<Destruction*>(payload);
    frame.self->Destroy();
    for (unsigned kind = 0; kind != sampleRegistryCount; ++kind) Unregister(frame.self, kind);
    frame.active = false;
}
void DestroyCleanup(void* payload) {
    auto& frame = *static_cast<Destruction*>(payload);
    if (frame.active) RemoveAll_4c96b0(frame.self);
}
}
void SampleWrapper::Initialize(SampleDescriptor* source) {
    descriptor = source;
    state = 0;
    voice1 = nullptr;
    voice0 = nullptr;
    voice2 = nullptr;
}
void SampleWrapper::Destroy() {
    ReleaseVoice(voice1);
    // Native holds the next handle before clearing the preceding field.
    void* const second = voice0;
    voice1 = nullptr;
    ReleaseVoice(second);
    void* const third = voice2;
    voice0 = nullptr;
    ReleaseVoice(third);
    const int oldState = state;
    voice2 = nullptr;
    if (oldState == 2) Unregister(this, At<signed char>(descriptor, 1));
    state = 0;
}
void SampleWrapper::Destruct() {
    Destruction frame{this, true};
    platform::RunWithRuntimeCleanup(DestroyBody, DestroyCleanup, &frame);
}
SampleWrapper* SampleWrapper::Delete(const volatile unsigned& flags) {
    Destruct();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0) {
        void* const pool = NFS_OBJ(bss_009120C4);
        if (pool != nullptr && this != nullptr) memory::Release_45f2e0(pool, this);
    }
    return this;
}
}
