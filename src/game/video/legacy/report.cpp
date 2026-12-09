#include <cstdarg>
#include "game/video/playback/movie_memory_hooks.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
bool AdoptSettings(void* settings);;
using AdoptSettingsFn = bool(void* settings);;
}  // namespace nfs::file

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
}  // namespace nfs::file



namespace nfs::sweep53 {

namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::sweep53

namespace nfs::video {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007F788E, 32 bytes. Reports through the hook whose pointer lives at
// 0x00909E54 (cdecl, five words, add esp,0x14): the text at 0x00890978,
// the argument, 0, 0 and the word at 0x00909E5C. Answers the hook's
// result. cdecl, `ret`.
using Report7f788eFn = int(const char* format, unsigned value,
                           unsigned zero1, unsigned zero2, unsigned extra);

int Report_7f788e(unsigned value) {
    return ::nfs::video::MovieAllocationHook<Report7f788eFn>()(
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), value, 0u, 0u,
        ::nfs::video::MovieMemoryHookState().context);
}
// 0x007F78C0, 38 bytes. Frees a block through the platform allocator: a
// 0x48-byte settings copy (size word first) is filled by 0x007ECDDF (cdecl,
// one word) and the allocator at +4 of it frees the block through its slot
// +4 (thiscall, the block and 0). The only caller (0x007F7F7A) does not
// read eax. cdecl, `ret`.
using Settings7f78c0Fn = bool (void* settings);
using Free7f78c0Fn = void NFS_THISCALL(void* allocator, void* block,
                                       int zero);

void Free_7f78c0(void* block) {
    unsigned settings[0x12];
    static_assert(sizeof(settings) == 0x48);
    settings[0] = 0x48u;
    ::nfs::Named<::nfs::file::AdoptSettingsFn>(&::nfs::file::AdoptSettings)(settings);
    void* const allocator = reinterpret_cast<void*>(settings[1]);
    Slot<Free7f78c0Fn>(allocator, 0x4)(allocator, block, 0);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f788e, nfs::video::Report_7f788e);
NFS_DIAGNOSTIC_CODE(0x007f788e, nfs::video::Report_7f788e);
NFS_BIND_CODE(0x007f78c0, nfs::video::Free_7f78c0);
NFS_DIAGNOSTIC_CODE(0x007f78c0, nfs::video::Free_7f78c0);
