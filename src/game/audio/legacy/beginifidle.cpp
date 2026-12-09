#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// BeginIfIdle, zSpeech.obj.

namespace nfs::audio {
void* NFS_THISCALL BlockAt40_4b1d60(void* self, unsigned* size);
}  // namespace nfs::audio

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& AtGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007007B0  104 bytes. Opening a request, unless the one global object says
// the world is in the state that forbids it.
bool NFS_THISCALL BeginIfIdle_7007b0(void* self) {
    void* const owner = AtGlobal<void*>(NFS_AT_INT(bss_00992230));
    if (owner != nullptr) {
        void* const held = At<void*>(owner, 0x88);
        if (held != nullptr && At<int>(held, 0x08) == 0x9a) {
            void* const again = AtGlobal<void*>(NFS_AT_INT(bss_00992230));
            if (again != nullptr) {
                void* const block = At<void*>(again, 0x88);
                if (block != nullptr) {
                    void* const entry =
                        audio::BlockAt40_4b1d60(block, nullptr);
                    if (entry != nullptr && At<int>(entry, 0x04) == 0x10) {
                        At<int>(self, 0x10) = 1;
                        At<unsigned char>(self, 0x19) = 1;
                    }
                }
            }
        }
    }
    if (At<unsigned char>(self, 0x19) != 0) {
        return false;
    }
    At<unsigned char>(self, 0x18) = 1;
    At<int>(self, 0x0c) = 0;
    return true;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x007007b0, nfs::sweep28::BeginIfIdle_7007b0);
NFS_DIAGNOSTIC_CODE(0x007007b0, nfs::sweep28::BeginIfIdle_7007b0);
