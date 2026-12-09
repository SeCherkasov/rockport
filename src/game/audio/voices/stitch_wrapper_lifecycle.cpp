#include "game/audio/voices/sample_wrapper.h"
#include "game/audio/voices/stitch_wrapper_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
void UnlinkSample_4cc5d0(void*, void*);
}
namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void*, void*);
}

namespace nfs::audio {
using namespace stitchdetail;
namespace {
void ReleaseOwnedSamples(void* payload) {
    static_cast<StitchWrapper*>(payload)->ReleaseAll();
}
void RestoreBase(void* payload) {
    static_cast<StitchWrapper*>(payload)->vtable = BaseTable();
}
}

StitchWrapper* StitchWrapper::Construct(const volatile unsigned& descriptorWord) {
    vtable = OwnTable();
    settings.level = 0x7fff;
    settings.unk_08 = 0x1000;
    settings.unk_00 = 0;
    settings.unk_0c = 0;
    settings.unk_10 = 0;
    settings.unk_14 = 0;
    // The physical incoming cell is loaded only after those publications.
    descriptor = reinterpret_cast<StitchDescriptor*>(descriptorWord);
    for (unsigned i = 0; i != 18; ++i) samples[i] = nullptr;
    return this;
}

void StitchWrapper::ReleaseAll() {
    for (unsigned i = 0; i != 18; ++i) {
        void* const sample = samples[i];
        if (sample == nullptr) continue;
        if (Word(sample) == 1) UnlinkSample_4cc5d0(sample, this);
        void* const current = samples[i];
        if (current != nullptr) {
            static_cast<SampleWrapper*>(current)->Destruct();
            void* const pool = NFS_OBJ(bss_009120C4);
            if (pool != nullptr) memory::Release_45f2e0(pool, current);
        }
        samples[i] = nullptr;
    }
    pending = 0;
}

void StitchWrapper::Destroy() {
    vtable = OwnTable();
    // Native 4CD543 credit0; funclet86C600 restores the base on unwind.
    platform::RunWithRuntimeCleanup(ReleaseOwnedSamples, RestoreBase, this);
    RestoreBase(this);
}

StitchWrapper* StitchWrapper::Delete(const volatile unsigned& flags) {
    Destroy();
    const auto& low = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((low & 1u) != 0) {
        void* const pool = NFS_OBJ(bss_009120C8, .field_00);
        if (pool != nullptr && this != nullptr) memory::Release_45f2e0(pool, this);
    }
    return this;
}

}  // namespace nfs::audio
