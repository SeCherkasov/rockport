#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ClassifyHost_825b6e(void);
}  // namespace nfs::audio



// Retained codec version initialization and scalar release entries.
namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00825B6E, the OS version probe (audio/classifyhost.cpp): cdecl, no
// words, reads no register.
using Version825bfaFn = int();

// 0x00825BFA, 17 bytes. The answer of the version probe 0x00825B6E goes
// to 0x009C2540 (read by audio/codec.cpp at 0x00828ED3, the same store
// Initialise_88deeb makes); answers `self`. No caller or reference in the
// image. Thiscall, no stack words, bare `ret`.
void* NFS_THISCALL SampleVersion_825bfa(void* self) {
    Global<int>(NFS_AT(bss_009C2540)) =
        ::nfs::Named<Version825bfaFn>(&::nfs::audio::ClassifyHost_825b6e)();
    return self;
}

// 0x00828AFD, CodecFree (audio/codecallocator.cpp): cdecl, one word.
using CodecFree826dd6Fn = void*(void* block);

// 0x00826DD6, 23 bytes. A deleting wrapper with nothing to destroy: with
// bit 0 of `flags` the object goes back through 0x00828AFD. Answers
// `self`. No caller or reference in the image; the twin of Delete_8268fd
// (audio/streamhandlers.cpp) with the other release door. Thiscall, one
// word, `ret 0x4`.
void* NFS_THISCALL Delete_826dd6(void* self, unsigned flags) {
    if ((flags & 1u) != 0u) {
        ::nfs::CodeAt<CodecFree826dd6Fn>(0x00828afdu)(self);
    }
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00825bfa, nfs::audio::SampleVersion_825bfa);
NFS_DIAGNOSTIC_CODE(0x00825bfa, nfs::audio::SampleVersion_825bfa);
NFS_BIND_CODE(0x00826dd6, nfs::audio::Delete_826dd6);
NFS_DIAGNOSTIC_CODE(0x00826dd6, nfs::audio::Delete_826dd6);
