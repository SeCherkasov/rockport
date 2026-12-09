#include "game/audio/voices/sample_wrapper.h"
#include "game/audio/voices/stitch_wrapper_detail.h"

namespace nfs::audio {
}
namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void*, void*);
}

namespace nfs::audio {
using namespace stitchdetail;

void StitchWrapper::Update(const volatile unsigned& settingsWord) {
    if (pending == 0) return;
    const void* const block = reinterpret_cast<const void*>(settingsWord);
    if (block != nullptr) CopySettings(settings, block);
    StitchDescriptor* const initialDescriptor = descriptor;
    pending = 0;
    if (initialDescriptor->sampleCount == 0) return;
    unsigned index = 0;
    do {
        void* const sample = samples[index];
        if (sample != nullptr) {
            UpdateSample_4cac10(static_cast<SampleWrapper*>(sample), &settings);
            void* const current = samples[index];
            if (Word(current) != 0) {
                pending = 1;
            } else {
                if (current != nullptr) {
                    static_cast<SampleWrapper*>(current)->Destruct();
                    void* const pool = NFS_OBJ(bss_009120C4);
                    if (pool != nullptr) memory::Release_45f2e0(pool, current);
                }
                samples[index] = nullptr;
            }
        }
        StitchDescriptor* const fresh = descriptor;
        const unsigned count = fresh->sampleCount;
        ++index;
        if (index >= count) break;
    } while (true);
}

}  // namespace nfs::audio
