#include "game/memory/runtime_memory.h"
#include "game/audio/state/audio_resource_names.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"
#include "game/file/bfile_system.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Bodies of zEAXSound2.obj that have no file of their own yet.

namespace nfs::file {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004EA520, 131 bytes. Loads a whole file by kind: its size is asked
// (0x0065F740); kind 0 takes the buffer from the audio memory manager
// 0x00912840 tagged 0x00899070 and keeps it at +0x20, kind 1 from the
// resident heap (0x00652AD0) at +0x24, kind 2 reads nowhere; other kinds
// stop there. The kind goes to +0x4 and the file, when it opens
// (0x0065F680, 1, 1), is read (0x0065F830) and closed (0x0065AED0).
// Thiscall, `ret 0x8`.
void NFS_THISCALL Load_4ea520(void* self, int kind, const char* name) {
    const int length = GetSize(name);
    const unsigned size = static_cast<unsigned>(length);
    void* buffer = nullptr;
    if (kind == 0) {
        buffer = ::nfs::audio::Alloc(
            size,
            ::nfs::audio::resource_names::MainMixMap(), 0u);
        At<void*>(self, 0x20u) = buffer;
    } else if (kind == 1) {
        buffer = ::nfs::memory::runtime::Allocate(size);
        At<void*>(self, 0x24u) = buffer;
    } else if (kind != 2) {
        return;
    }
    At<int>(self, 0x4u) = kind;
    auto* const file = BFileSystem::Open(name, 1, 1);
    if (file != nullptr) {
        Read(file, buffer, length);
        Close(file);
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x004ea520, nfs::file::Load_4ea520);
NFS_DIAGNOSTIC_CODE(0x004ea520, nfs::file::Load_4ea520);
